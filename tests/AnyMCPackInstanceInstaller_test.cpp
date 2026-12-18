/* AnyMC Launcher — tests d'installation d'instance complete. */
#include "AnyMCPackInstanceInstallerTest.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#include "anypacks/AnyMCPackInstanceInstaller.h"
#include "quazip/quazip.h"
#include "quazip/quazipfile.h"

namespace
{
void addFile(QuaZip& zip, const QString& name, const QByteArray& content)
{
    QuaZipFile file(&zip);
    if (!file.open(QIODevice::WriteOnly, QuaZipNewInfo(name, name)))
    {
        return;
    }
    file.write(content);
    file.close();
}
}  // namespace

void AnyMCPackInstanceInstallerTest::initTestCase()
{
    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "dossier temporaire indisponible");
    m_tempDir = dir.path();
    dir.setAutoRemove(false);

    m_instancesDir = m_tempDir + "/instances";
    QVERIFY(QDir().mkpath(m_instancesDir));

    m_archivePath = m_tempDir + "/pack.zip";
}

void AnyMCPackInstanceInstallerTest::cleanupTestCase()
{
    QDir(m_tempDir).removeRecursively();
}

void AnyMCPackInstanceInstallerTest::makeArchive(const QString& zipPath, const QString& instanceCfg, bool withJunk, bool withHostile)
{
    QFile::remove(zipPath);
    QuaZip zip(zipPath);
    QVERIFY(zip.open(QuaZip::mdCreate));

    // les entrees de dossier comptent comme des fichiers dans QuaZip
    addFile(zip, "instance.cfg", instanceCfg.toUtf8());
    addFile(zip, "mmc-pack.json", QByteArray("{\"components\": [], \"formatVersion\": 1}"));
    addFile(zip, ".minecraft/mods/mod-a.jar", QByteArray("PK mod a"));
    addFile(zip, ".minecraft/mods/mod-b.jar", QByteArray("PK mod b"));
    addFile(zip, ".minecraft/config/some-mod.cfg", QByteArray("key=value"));
    addFile(zip, ".minecraft/defaultconfigs/essential.cfg", QByteArray("x=1"));
    addFile(zip, ".minecraft/resourcepacks/pack.zip", QByteArray("PK resourcepack"));
    addFile(zip, ".minecraft/shaderpacks/shader.zip", QByteArray("PK shader"));
    addFile(zip, ".minecraft/texturepacks/tex.zip", QByteArray("PK texture"));
    addFile(zip, ".minecraft/essential/config.json", QByteArray("{}"));
    addFile(zip, ".minecraft/.voxy/cache.bin", QByteArray("voxy data"));
    addFile(zip, ".minecraft/options.txt", QByteArray("version:5023\n"));
    addFile(zip, ".minecraft/servers.dat", QByteArray("servers"));
    addFile(zip, ".minecraft/icon.png", QByteArray("icon"));

    if (withJunk)
    {
        addFile(zip, ".minecraft/.fabric/loader-0.20.1.jar", QByteArray("cache loader"));
        addFile(zip, ".minecraft/logs/latest.log", QByteArray("log"));
        addFile(zip, ".minecraft/crash-reports/crash.txt", QByteArray("crash"));
        addFile(zip, ".minecraft/saves/MyWorld/level.dat", QByteArray("monde"));
        addFile(zip, ".minecraft/screenshots/shot.png", QByteArray("shot"));
        addFile(zip, ".minecraft/command_history.txt", QByteArray("cmd"));
        addFile(zip, ".minecraft/win_event1792888189771.txt", QByteArray("event"));
        addFile(zip, ".cache/somecache", QByteArray("cache"));
    }
    if (withHostile)
    {
        addFile(zip, "../evil.txt", QByteArray("evil"));
        addFile(zip, ".minecraft/../../evil2.txt", QByteArray("evil2"));
    }
    zip.close();
}

void AnyMCPackInstanceInstallerTest::test_fullInstance_installed()
{
    makeArchive(m_archivePath,
                "name=Ancien nom\niconKey=default\nInstanceType=OneSix\n",
                true, false);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Anyxir 1.21.11", result, error),
             qPrintable(error));

    QDir root(result.instanceRoot);
    QVERIFY(root.exists());
    // toutes les donnees utiles sont la
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/instance.cfg"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/mmc-pack.json"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/mods/mod-a.jar"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/mods/mod-b.jar"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/config/some-mod.cfg"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/defaultconfigs/essential.cfg"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/resourcepacks/pack.zip"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/shaderpacks/shader.zip"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/texturepacks/tex.zip"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/essential/config.json"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/.voxy/cache.bin"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/options.txt"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/icon.png"));
    QVERIFY(!result.installedFiles.isEmpty());
    // le staging a bien ete renomme : aucun dossier de travail ne traine
    const auto leftovers = QDir(m_instancesDir).entryList(QStringList() << ".anymc-staging-*", QDir::Dirs | QDir::NoDotAndDotDot);
    QVERIFY2(leftovers.isEmpty(), qPrintable(leftovers.join(", ")));
}

void AnyMCPackInstanceInstallerTest::test_cachesAndPersonalData_removed()
{
    makeArchive(m_archivePath,
                "name=Ancien nom\niconKey=default\n",
                true, false);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Anyxir 26.3", result, error),
             qPrintable(error));

    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/.fabric/loader-0.20.1.jar"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/logs"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/crash-reports"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/saves"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/screenshots"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/command_history.txt"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/win_event1792888189771.txt"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.cache"));
    // et elles sont listees
    QVERIFY(result.removedEntries.contains(".fabric"));
    QVERIFY(result.removedEntries.contains("logs"));
    QVERIFY(result.removedEntries.contains("saves"));
    QVERIFY(result.removedEntries.contains("win_event1792888189771.txt"));
    // les mods, eux, sont toujours la
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/mods/mod-a.jar"));
}

void AnyMCPackInstanceInstallerTest::test_instanceConfig_sanitized()
{
    // instance.cfg tel qu il sort de la machine du createur du paquet
    const QString cfg = "IgnoreJavaCompatibility=false\n"
                        "JavaArchitecture=64\n"
                        "JavaPath=C:/Users/akram/Documents/java/jdk-21/bin/javaw.exe\n"
                        "JavaVersion=21.0.4\n"
                        "OverrideJavaLocation=true\n"
                        "OverrideMemory=false\n"
                        "iconKey=default\n"
                        "lastLaunchTime=1796075998054\n"
                        "name=1.21.11\n"
                        "notes=\n"
                        "totalTimePlayed=65499\n"
                        "lastTimePlayed=232\n";
    makeArchive(m_archivePath, cfg, false, false);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Anyxir sanitize", result, error),
             qPrintable(error));

    QFile config(result.instanceRoot + "/instance.cfg");
    QVERIFY(config.open(QFile::ReadOnly | QFile::Text));
    const QString content = QString::fromUtf8(config.readAll());
    config.close();

    QVERIFY2(!content.contains("JavaPath=C:/Users", Qt::CaseInsensitive), "chemin Java du createur encore present");
    QVERIFY2(content.contains("OverrideJavaLocation=false", Qt::CaseInsensitive), "OverrideJavaLocation neutralise");
    QVERIFY2(content.contains("totalTimePlayed=0", Qt::CaseInsensitive), "temps de jeu remis a zero");
    QVERIFY2(!content.contains("lastLaunchTime", Qt::CaseInsensitive), "date de dernier lancement supprimee");
    // le reste est preserve
    QVERIFY(content.contains("JavaVersion=21.0.4"));
    QVERIFY(content.contains("name=1.21.11"));
    QVERIFY(content.contains("OverrideMemory=false"));
}

void AnyMCPackInstanceInstallerTest::test_archiveWithoutConfig_rejected()
{
    QFile::remove(m_archivePath);
    QuaZip zip(m_archivePath);
    QVERIFY(zip.open(QuaZip::mdCreate));
    addFile(zip, "mods-only/mod.jar", QByteArray("PK"));
    zip.close();

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY(!AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Pas une instance", result, error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QDir(m_instancesDir + "/Pas-une-instance").exists());
    QVERIFY(QDir(m_instancesDir).entryList(QStringList() << ".anymc-staging-*", QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
}

void AnyMCPackInstanceInstallerTest::test_folderAlreadyExists_rejected()
{
    makeArchive(m_archivePath, "name=x\n", false, false);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Deja la", result, error));

    // deuxieme installation du meme nom : echec, ancienne intacte
    AnyMC::AnyMCPackInstanceInstaller::Result result2;
    QString error2;
    QVERIFY(!AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Deja la", result2, error2));
    QVERIFY(!error2.isEmpty());
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/instance.cfg"));
    QVERIFY(QDir(m_instancesDir).entryList(QStringList() << ".anymc-staging-*", QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
}

void AnyMCPackInstanceInstallerTest::test_hostilePaths_neverExtracted()
{
    makeArchive(m_archivePath, "name=x\n", false, true);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Hostile paths", result, error),
             qPrintable(error));
    QVERIFY(!QFileInfo::exists(m_instancesDir + "/evil.txt"));
    QVERIFY(!QFileInfo::exists(m_instancesDir + "/evil2.txt"));
    QVERIFY(!QFileInfo::exists(m_tempDir + "/evil.txt"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/../../evil2.txt"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/instance.cfg"));
}

void AnyMCPackInstanceInstallerTest::test_instanceConfigWithoutJava_keptIntact()
{
    makeArchive(m_archivePath, "IgnoreJavaCompatibility=false\niconKey=default\nname=source\n", false, false);

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Config simple", result, error),
             qPrintable(error));

    QFile config(result.instanceRoot + "/instance.cfg");
    QVERIFY(config.open(QFile::ReadOnly | QFile::Text));
    const QString content = QString::fromUtf8(config.readAll());
    config.close();
    QVERIFY(content.contains("IgnoreJavaCompatibility=false"));
    QVERIFY(content.contains("iconKey=default"));
    QVERIFY(content.contains("name=source"));
}

void AnyMCPackInstanceInstallerTest::test_nothingLeftAfterFailure()
{
    // une archive corrompue : l installation echoue et ne laisse rien
    QFile::remove(m_archivePath);
    QFile broken(m_archivePath);
    QVERIFY(broken.open(QFile::WriteOnly));
    broken.write(QByteArray(64, 'x'));
    broken.close();

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY(!AnyMC::AnyMCPackInstanceInstaller::install(m_archivePath, m_instancesDir, "Archive cassee", result, error));
    // aucun dossier de travail ne survit, et aucune instance "Archive cassee" n est creee
    QVERIFY(QDir(m_instancesDir).entryList(QStringList() << ".anymc-staging-*", QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
    QVERIFY(!QDir(m_instancesDir + "/Archive-cassee").exists());
}

void AnyMCPackInstanceInstallerTest::test_realArchive_optional()
{
    // Integration lourde : demande une vraie archive d instance. Ignoree
    // (skip) dans les runs normaux pour ne pas dependre du reseau ni d un
    // fichier de 400+ Mo.
    const QString archive = QString::fromLocal8Bit(qgetenv("ANYMC_E2E_INSTANCE_ARCHIVE"));
    if (archive.isEmpty() || !QFileInfo::exists(archive))
    {
        QSKIP("ANYMC_E2E_INSTANCE_ARCHIVE absent ou invalide : test d integration ignore.");
    }

    AnyMC::AnyMCPackInstanceInstaller::Result result;
    QString error;
    QVERIFY2(AnyMC::AnyMCPackInstanceInstaller::install(archive, m_instancesDir, "Anyxir E2E 26.3", result, error),
             qPrintable(error));

    QDir root(result.instanceRoot);
    QVERIFY(root.exists());
    // coeur d une instance complete
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/instance.cfg"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/mmc-pack.json"));
    QVERIFY(QFileInfo::exists(result.instanceRoot + "/.minecraft/options.txt"));
    // mods, config, resourcepacks, shaderpacks : tout conserve
    QVERIFY(QDir(result.instanceRoot + "/.minecraft/mods").exists());
    QVERIFY(!QDir(result.instanceRoot + "/.minecraft/mods").entryList(QStringList() << "*.jar", QDir::Files).isEmpty());
    QVERIFY(QDir(result.instanceRoot + "/.minecraft/config").exists());
    QVERIFY(QDir(result.instanceRoot + "/.minecraft/resourcepacks").exists());
    QVERIFY(!QDir(result.instanceRoot + "/.minecraft/resourcepacks").entryList(QDir::Files).isEmpty());
    QVERIFY(QDir(result.instanceRoot + "/.minecraft/shaderpacks").exists());
    // caches et bruit retires
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/.fabric"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/logs"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/saves"));
    QVERIFY(!QFileInfo::exists(result.instanceRoot + "/.minecraft/screenshots"));
    QVERIFY(QDir(result.instanceRoot + "/.minecraft").entryList(QStringList() << "win_event*", QDir::Files).isEmpty());
    // instance.cfg neutralise
    QFile config(result.instanceRoot + "/instance.cfg");
    QVERIFY(config.open(QFile::ReadOnly | QFile::Text));
    const QString content = QString::fromUtf8(config.readAll());
    config.close();
    QVERIFY(!content.contains("JavaPath=C:/Users", Qt::CaseInsensitive));
    QVERIFY(content.contains("OverrideJavaLocation=false", Qt::CaseInsensitive));
    QVERIFY(content.contains("totalTimePlayed=0", Qt::CaseInsensitive));
    // aucun dossier de travail residuel
    QVERIFY(QDir(m_instancesDir).entryList(QStringList() << ".anymc-staging-*", QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
    qDebug() << "E2E instance reelle :" << result.installedFiles.size() << "fichiers, caches retires :" << result.removedEntries;
}

QTEST_GUILESS_MAIN(AnyMCPackInstanceInstallerTest)