#include "AnyMCPackInstallTask.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QSaveFile>

#include "quazip/quazip.h"
#include "quazip/quazipfile.h"

#include "Application.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "anypacks/AnyMCPackInstanceInstaller.h"
#include "icons/IconList.h"
#include "icons/IconUtils.h"
#include "settings/INISettingsObject.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "modplatform/ModAPI.h"
#include "net/Download.h"
#include "net/NetJob.h"

namespace
{
/*! Version de loader Fabric utilisee quand le catalogue n en precise pas. */
const QString kDefaultFabricLoader = "0.20.1";

/*! Extensions reellement installees : le reste de l archive est ignore. */
bool isModFile(const QString& name)
{
    return name.endsWith(".jar", Qt::CaseInsensitive) || name.endsWith(".zip", Qt::CaseInsensitive)
           || name.endsWith(".litemod", Qt::CaseInsensitive);
}

/*! Un chemin d archive ne doit jamais sortir du dossier cible. */
bool isSafeEntryPath(const QString& entryName)
{
    if (entryName.isEmpty())
    {
        return false;
    }
    const QString path = QDir::cleanPath(entryName);
    if (path.startsWith("..") || path.contains("/../") || QFileInfo(entryName).isAbsolute())
    {
        return false;
    }
    return !path.contains(':');
}

QString sha256OfFile(const QString& path, bool& ok)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly))
    {
        ok = false;
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    // Lecture par tranches avec cession du thread GUI : un addData() d affilee
    // sur une archive de plusieurs centaines de Mo gele la fenetre pendant
    // des secondes (DWM affiche une image figee, la badge n arrive jamais a
    // l ecran). Meme mecanisme que la boucle d attente du telechargement.
    constexpr qint64 kChunkBytes = 4 * 1024 * 1024;
    QElapsedTimer yieldTimer;
    yieldTimer.start();
    while (!file.atEnd())
    {
        const QByteArray chunk = file.read(kChunkBytes);
        if (chunk.isEmpty())
        {
            ok = false;
            return {};
        }
        hash.addData(chunk);
        if (yieldTimer.elapsed() >= 50)
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents);
            yieldTimer.restart();
        }
    }
    ok = true;
    return hash.result().toHex();
}
}  // namespace

AnyMCPackInstallTask::AnyMCPackInstallTask(const AnyMCPack& pack, QObject* parent)
    : SequentialTask(parent), m_pack(pack)
{
    setStatus(tr("Preparation de l'installation de %1").arg(m_pack.name));
}

QString AnyMCPackInstallTask::instanceId() const
{
    return m_instanceId;
}

QStringList AnyMCPackInstallTask::installedFiles() const
{
    return m_installedFiles;
}

void AnyMCPackInstallTask::executeTask()
{
    setStatus(tr("Preparation de l'instance pour %1").arg(m_pack.name));
    // Une instance complete apporte son propre instance.cfg et son profil :
    // prepareInstance() creerait une instance Fabric vide en plus de celle
    // extraite de l archive (doublon). Seul mods-only a besoin d une instance
    // preexistante ou creee par le launcher.
    if (!m_pack.isFullInstance())
    {
        if (!prepareInstance())
        {
            emitFailed(tr("Impossible de preparer l'instance pour %1.").arg(m_pack.name));
            return;
        }
    }
    if (!downloadArchive())
    {
        emitFailed(tr("Telechargement de %1 interrompu.").arg(m_pack.fileName));
        return;
    }
    if (!verifyArchive())
    {
        emitFailed(tr("Verification de %1 echouee : archive refusee.").arg(m_pack.fileName));
        return;
    }
    if (!installArchiveTask())
    {
        emitFailed(tr("Installation de %1 echouee.").arg(m_pack.fileName));
        return;
    }
    finalizeInstance();
    emitSucceeded();
}

bool AnyMCPackInstallTask::installArchiveTask()
{
    // Le chemin d installation depend du type de paquet : une instance
    // complete n'est PAS une liste de mods a la racine.
    if (!m_pack.isFullInstance())
    {
        return installArchive();
    }

    setStatus(tr("Extraction de l'instance complete %1").arg(m_pack.name));

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    // Le dossier porte la version du paquet : une mise a jour cree donc un
    // nouveau dossier au lieu d echouer sur un dossier deja present. Le nom
    // affiche dans le launcher reste lisible.
    const QString folderName = m_pack.name + " " + m_pack.minecraftVersion + " v" + m_pack.version;
    if (!AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath,
                                                    APPLICATION->settings()->get("InstanceDir").toString(),
                                                    folderName,
                                                    result,
                                                    error))
    {
        setStatus(tr("Extraction echouee : %1").arg(error));
        return false;
    }

    QString instanceId;
    if (!polishImportedInstance(result.instanceRoot, instanceId))
    {
        // L'instance est sur le disque mais inutilisable : on la retire pour
        // ne pas laisser une installation partielle. L ancienne instance
        // d'une eventuelle mise a jour reste intacte.
        setStatus(tr("Instance extraite mais invalide, retrait."));
        FS::deletePath(result.instanceRoot);
        return false;
    }

    // Etat local : permet l affichage Mettre a jour et de retrouver
    // l instance lors d une prochaine version.
    AnyMC::PackInstallState(APPLICATION->settings()).record(m_pack.id, m_pack.version, instanceId);
    m_instanceId = instanceId;

    // Mise a jour : l ancienne instance part a la corbeille seulement
    // maintenant que la nouvelle est valide et verifiee.
    trashPreviousInstance();

    setStatus(tr("Instance %1 installee : %2 fichiers.").arg(m_pack.name).arg(result.installedFiles.size()));
    return true;
}

bool AnyMCPackInstallTask::polishImportedInstance(const QString& instanceRoot, QString& instanceId)
{
    APPLICATION->instances()->loadList();

    InstancePtr found;
    for (int i = 0; i < APPLICATION->instances()->count(); ++i)
    {
        auto candidate = APPLICATION->instances()->at(i);
        if (candidate->instanceRoot() == QFileInfo(instanceRoot).absoluteFilePath())
        {
            found = candidate;
            break;
        }
    }
    if (!found)
    {
        setStatus(tr("L'instance extraite n'apparait pas dans la liste."));
        return false;
    }

    // Le nom et les statistiques viennent du paquet, jamais de l'archive du
    // createur (nom court, temps de jeu personnel).
    found->resetTimePlayed();
    found->setName(m_pack.name + " " + m_pack.minecraftVersion);
    found->saveNow();

    // Icone du paquet si l'archive en fournit une.
    const QString iconKey = found->iconKey();
    const QString iconPath = IconUtils::findBestIconIn(found->instanceRoot(), iconKey);
    if (!iconPath.isNull() && QFile::exists(iconPath))
    {
        auto iconList = APPLICATION->icons();
        if (iconList->iconFileExists(iconKey))
        {
            iconList->deleteIcon(iconKey);
        }
        iconList->installIcons({ iconPath });
    }

    instanceId = found->id();
    return true;
}

void AnyMCPackInstallTask::trashPreviousInstance()
{
    // Ancienne instance liee a ce paquet (mise a jour). Rien a faire si
    // l'instance actuelle est celle que l'on vient de creer.
    const QString previousInstanceId = AnyMC::PackInstallState(APPLICATION->settings()).instanceId(m_pack.id);
    if (previousInstanceId.isEmpty() || previousInstanceId == m_instanceId)
    {
        return;
    }
    auto previousInstance = APPLICATION->instances()->getInstanceById(previousInstanceId);
    if (!previousInstance)
    {
        return;  // deja supprimee par l utilisateur
    }
    setStatus(tr("Ancienne instance %1 mise a la corbeille.").arg(previousInstance->name()));
    APPLICATION->instances()->trashInstance(previousInstanceId);
}

bool AnyMCPackInstallTask::prepareInstance()
{
    // Une instance Fabric existante et compatible est reutilisee.
    const auto instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i)
    {
        auto instance = instances->at(i);
        auto mcInstance = std::dynamic_pointer_cast<MinecraftInstance>(instance);
        if (!mcInstance)
        {
            continue;
        }
        auto profile = mcInstance->getPackProfile();
        if (!profile)
        {
            continue;
        }
        auto minecraft = profile->getComponent("net.minecraft");
        if (minecraft && minecraft->getVersion() == m_pack.minecraftVersion
            && profile->getModLoaders().testFlag(ModAPI::Fabric))
        {
            m_instance = mcInstance;
            m_instanceId = mcInstance->id();
            setStatus(tr("Instance existante reutilisee : %1").arg(mcInstance->name()));
            return true;
        }
    }

    // Sinon on cree l'instance, comme le fait la creation vanilla.
    const QString instancesDir = APPLICATION->settings()->get("InstanceDir").toString();
    const QString folderName = FS::RemoveInvalidFilenameChars(m_pack.name + "-" + m_pack.minecraftVersion, '-');
    // InstanceList stocke des chemins absolus : on doit comparer la meme chose.
    const QString stagingPath = QFileInfo(FS::PathCombine(instancesDir, folderName)).absoluteFilePath();
    if (QFileInfo::exists(stagingPath))
    {
        setStatus(tr("Le dossier %1 existe deja.").arg(folderName));
        return false;
    }

    auto instanceSettings = std::make_shared<INISettingsObject>(FS::PathCombine(stagingPath, "instance.cfg"));
    instanceSettings->suspendSave();
    {
        MinecraftInstance inst(APPLICATION->settings(), instanceSettings, stagingPath);
        auto components = inst.getPackProfile();
        components->buildingFromScratch();
        components->setComponentVersion("net.minecraft", m_pack.minecraftVersion, true);

        const QString loaderVersion = m_pack.loaderVersion.isEmpty() ? kDefaultFabricLoader : m_pack.loaderVersion;
        components->setComponentVersion("net.fabricmc.fabric-loader", loaderVersion);

        inst.setName(m_pack.name + " " + m_pack.minecraftVersion);
        inst.setIconKey("default");
    }
    instanceSettings->resumeSave();

    // On recharge la liste pour voir la nouvelle instance.
    APPLICATION->instances()->loadList();
    InstancePtr created;
    for (int i = 0; i < APPLICATION->instances()->count(); ++i)
    {
        auto candidate = APPLICATION->instances()->at(i);
        if (candidate->instanceRoot() == stagingPath)
        {
            created = candidate;
            break;
        }
    }
    if (!created)
    {
        setStatus(tr("L'instance creee est introuvable."));
        return false;
    }
    m_instance = std::dynamic_pointer_cast<MinecraftInstance>(created);
    if (!m_instance)
    {
        setStatus(tr("L'instance creee n'est pas une instance Minecraft."));
        return false;
    }
    m_instanceId = m_instance->id();
    setStatus(tr("Instance creee : %1").arg(m_instance->name()));
    return true;
}

bool AnyMCPackInstallTask::downloadArchive()
{
    const QString tempDir = FS::PathCombine(APPLICATION->root(), "anymc-packs");
    FS::ensureFolderPathExists(tempDir);
    m_archivePath = FS::PathCombine(tempDir, m_pack.fileName);

    if (QFileInfo::exists(m_archivePath))
    {
        qDebug() << "AnyMC: archive deja telechargee" << m_archivePath;
        setStatus(tr("Archive deja presente : %1").arg(m_pack.fileName));
        return true;
    }

    setStatus(tr("Telechargement de %1").arg(m_pack.fileName));
    setProgress(0, m_pack.sizeBytes);

    auto job = new NetJob("AnyMC pack download", APPLICATION->network());
    auto download = Net::Download::makeFile(m_pack.downloadUrl, m_archivePath);
    download->setProgress(m_pack.sizeBytes, m_pack.sizeBytes);
    job->addNetAction(download);
    connect(job, &NetJob::succeeded, this, [this]() { m_downloadSucceeded = true; });
    connect(job, &NetJob::failed, this, [this](const QString& reason) {
        m_downloadError = reason;
        m_downloadFailed = true;
    });
    connect(job, &NetJob::progress, this, [this](qint64 current, qint64 total) { setProgress(current, total); });

    m_downloadSucceeded = false;
    m_downloadFailed = false;
    job->start();
    while (!m_downloadSucceeded && !m_downloadFailed)
    {
        QCoreApplication::processEvents();
    }
    if (m_downloadFailed)
    {
        setStatus(tr("Echec du telechargement : %1").arg(m_downloadError));
        return false;
    }
    return QFileInfo::exists(m_archivePath);
}

bool AnyMCPackInstallTask::verifyArchive()
{
    setStatus(tr("Verification de %1").arg(m_pack.fileName));

    const qint64 actualSize = QFileInfo(m_archivePath).size();
    if (actualSize != m_pack.sizeBytes)
    {
        setStatus(tr("Taille incorrecte : %1 octets au lieu de %2.").arg(actualSize).arg(m_pack.sizeBytes));
        return false;
    }

    bool ok = false;
    const QString actualHash = sha256OfFile(m_archivePath, ok);
    if (!ok)
    {
        setStatus(tr("Lecture de l'archive impossible."));
        return false;
    }
    if (actualHash.compare(m_pack.sha256, Qt::CaseInsensitive) != 0)
    {
        setStatus(tr("SHA-256 differente : archive refusee."));
        qWarning() << "AnyMC: SHA-256 attendu" << m_pack.sha256 << "obtenu" << actualHash;
        return false;
    }
    return true;
}

bool AnyMCPackInstallTask::installArchive()
{
    setStatus(tr("Installation des mods dans l'instance"));

    QuaZip archive(m_archivePath);
    if (!archive.open(QuaZip::mdUnzip))
    {
        setStatus(tr("Archive illisible."));
        return false;
    }

    const QString modsDir = m_instance->modsRoot();
    FS::ensureFolderPathExists(modsDir);

    const QStringList names = archive.getFileNameList();
    int installed = 0;
    for (const QString& name : names)
    {
        if (!isModFile(name))
        {
            continue;  // pas un mod : on ignore
        }
        if (!isSafeEntryPath(name))
        {
            setStatus(tr("Chemin d'archive refuse : %1").arg(name));
            archive.close();
            return false;
        }
        if (name.contains('/'))
        {
            continue;  // seuls les fichiers a la racine sont des mods
        }
        if (!archive.setCurrentFile(name))
        {
            continue;
        }

        QuaZipFile file(&archive);
        if (!file.open(QIODevice::ReadOnly))
        {
            setStatus(tr("Entree illisible : %1").arg(name));
            archive.close();
            return false;
        }

        const QString target = FS::PathCombine(modsDir, QFileInfo(name).fileName());
        if (QFileInfo::exists(target))
        {
            // Jamais d'ecrasement silencieux.
            m_skippedFiles.append(QFileInfo(name).fileName());
            file.close();
            continue;
        }

        QSaveFile out(target);
        if (!out.open(QIODevice::WriteOnly))
        {
            setStatus(tr("Ecriture impossible : %1").arg(target));
            file.close();
            archive.close();
            return false;
        }
        out.write(file.readAll());
        if (!out.commit())
        {
            setStatus(tr("Ecriture echouee : %1").arg(target));
            file.close();
            archive.close();
            return false;
        }
        file.close();

        m_installedFiles.append(QFileInfo(name).fileName());
        ++installed;
        setProgress(installed, names.size());
    }
    archive.close();

    if (!m_skippedFiles.isEmpty())
    {
        setStatus(tr("%1 fichiers ignores car deja presents.").arg(m_skippedFiles.size()));
        qDebug() << "AnyMC: fichiers deja presents, non ecrases :" << m_skippedFiles;
    }
    return true;
}

bool AnyMCPackInstallTask::finalizeInstance()
{
    if (m_instance)
    {
        m_instance->saveNow();
    }
    if (m_pack.isFullInstance())
    {
        setStatus(tr("Instance complete installee : %1").arg(m_instanceId));
    }
    else
    {
        setStatus(tr("Installe : %1 mods.").arg(m_installedFiles.size()));
    }
    return true;
}

#include "moc_AnyMCPackInstallTask.cpp"