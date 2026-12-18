#include "AnyMCPackInstanceInstaller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUuid>

#include "FileSystem.h"
#include "MMCZip.h"

#include "quazip/quazip.h"

namespace AnyMC
{
namespace
{
/*! Entrees retirees de l'archive : caches du loader, journaux, bruit et
 *  donnees personnelles du createur du paquet (temps de jeu traite a part,
 *  sauvegardes et captures non distribuees). */
const QStringList kJunkEntries = {
    ".fabric",
    "logs",
    "crash-reports",
    ".cache",
    "saves",
    "screenshots",
    "command_history.txt",
};

bool isJunkName(const QString& name)
{
    for (const QString& junk : kJunkEntries)
    {
        if (name.compare(junk, Qt::CaseInsensitive) == 0)
        {
            return true;
        }
    }
    // Fichiers d evenements Windows generes par le jeu.
    return name.startsWith("win_event", Qt::CaseInsensitive);
}

/*! Supprime recursivement les dossiers vides (hors racine). */
void removeEmptyDirs(const QString& root)
{
    QDir dir(root);
    const auto entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& entry : entries)
    {
        const QString child = dir.absoluteFilePath(entry);
        removeEmptyDirs(child);
        QDir childDir(child);
        if (childDir.isEmpty())
        {
            childDir.removeRecursively();
        }
    }
}

/*! Neutralise ce qui ferait echouer le lancement sur une autre machine et
 *  supprime les statistiques personnelles du createur. */
bool sanitizeInstanceConfig(const QString& path, QStringList& removed)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly | QFile::Text))
    {
        return false;  // pas de instance.cfg lisible : echec
    }
    const QString original = QString::fromUtf8(file.readAll());
    file.close();

    QStringList kept;
    const auto lines = original.split('\n');
    for (QString line : lines)
    {
        const QString trimmed = line.trimmed();
        const QString key = trimmed.section('=', 0, 0).trimmed();
        const QString lowerKey = key.toLower();

        if (lowerKey == "javapath")
        {
            // Chemin Java de la machine du createur : retire.
            removed.append(key);
            continue;
        }
        if (lowerKey == "overridejavalocation")
        {
            line = "OverrideJavaLocation=false";
        }
        else if (lowerKey == "overridememlocation" || lowerKey == "overridememory")
        {
            // rien : ces cles n existent pas, on ne touche a rien
        }
        else if (lowerKey == "lastlaunchtime")
        {
            removed.append(key);
            continue;
        }
        else if (lowerKey == "totaltimeplayed" || lowerKey == "lasttimeplayed")
        {
            line = QString("%1=0").arg(key);
        }
        kept.append(line);
    }

    if (!file.open(QFile::WriteOnly | QFile::Text | QFile::Truncate))
    {
        return false;
    }
    file.write(kept.join('\n').toUtf8());
    file.close();
    return true;
}

}  // namespace

bool AnyMCPackInstanceInstaller::install(const QString& archivePath,
                                         const QString& instancesDir,
                                         const QString& instanceFolderName,
                                         Result& result,
                                         QString& error)
{
    if (!QFileInfo::exists(archivePath))
    {
        error = QString("Archive introuvable : %1").arg(archivePath);
        return false;
    }
    if (instanceFolderName.isEmpty())
    {
        error = QString("Nom de dossier d'instance vide.");
        return false;
    }

    QuaZip archive(archivePath);
    if (!archive.open(QuaZip::mdUnzip))
    {
        error = QString("Archive illisible : %1").arg(archivePath);
        return false;
    }

    // L'instance peut etre a la racine ou dans un sous-dossier.
    QSet<const QString> wanted{{ QString("instance.cfg") }};
    auto found = MMCZip::findFolderOfFileInZip(&archive, wanted);
    const QString root = found.first;
    const QString configName = found.second;
    if (configName != "instance.cfg")
    {
        error = QString("L'archive ne contient pas de fichier instance.cfg : ce n'est pas une instance complete.");
        archive.close();
        return false;
    }

    const QString staging = FS::PathCombine(instancesDir, QString(".anymc-staging-") + QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!FS::ensureFolderPathExists(staging))
    {
        error = QString("Creation du dossier de travail impossible : %1").arg(staging);
        archive.close();
        return false;
    }

    const auto extracted = MMCZip::extractSubDir(&archive, root, staging);
    archive.close();
    if (!extracted)
    {
        FS::deletePath(staging);
        error = QString("Extraction de l'archive echouee.");
        return false;
    }

    QString configPath = FS::PathCombine(staging, root, "instance.cfg");
    if (!QFileInfo::exists(configPath))
    {
        FS::deletePath(staging);
        error = QString("Extraction terminee sans instance.cfg : installation abandonnee.");
        return false;
    }

    // Nettoyage : caches, journaux, donnees personnelles du createur.
    QDir stagingDir(staging);
    const auto topEntries = stagingDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& entry : topEntries)
    {
        if (isJunkName(entry))
        {
            const QString target = stagingDir.absoluteFilePath(entry);
            if (FS::deletePath(target))
            {
                result.removedEntries.append(entry);
            }
        }
    }
    // Meme nettoyage dans le dossier du jeu s'il est imbrique.
    const QString gameDir = FS::PathCombine(staging, root.isEmpty() ? QString(".minecraft") : root);
    if (root.isEmpty())
    {
        QDir gameDirObject(gameDir);
        if (gameDirObject.exists())
        {
            const auto gameEntries = gameDirObject.entryList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name);
            for (const QString& entry : gameEntries)
            {
                if (isJunkName(entry))
                {
                    const QString target = gameDirObject.absoluteFilePath(entry);
                    if (FS::deletePath(target))
                    {
                        result.removedEntries.append(entry);
                    }
                }
            }
        }
    }

    QStringList removedKeys;
    if (!sanitizeInstanceConfig(configPath, removedKeys))
    {
        FS::deletePath(staging);
        error = QString("Nettoyage de instance.cfg impossible : %1").arg(configPath);
        return false;
    }

    removeEmptyDirs(staging);

    // Dossier final : nom valide et inexistant.
    const QString finalPath = FS::PathCombine(instancesDir, FS::RemoveInvalidFilenameChars(instanceFolderName, '-'));
    if (QFileInfo::exists(finalPath))
    {
        FS::deletePath(staging);
        error = QString("Le dossier %1 existe deja.").arg(FS::RemoveInvalidFilenameChars(instanceFolderName, '-'));
        return false;
    }

    if (!QDir().rename(staging, finalPath))
    {
        FS::deletePath(staging);
        error = QString("Deplacement de l'instance vers %1 echoue.").arg(finalPath);
        return false;
    }

    result.instanceRoot = finalPath;
    result.installedFiles = extracted.value();
    return true;
}

}  // namespace AnyMC