/* AnyMC Launcher — sauvegardes des mondes, explication des crashs, packs
 * renommes, modpacks exportes et statut Discord. */
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLocalServer>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

#include "DiscordStatus.h"
#include "GZip.h"
#include "MMCZip.h"
#include "launch/CrashExplainer.h"
#include "minecraft/World.h"
#include "minecraft/WorldBackup.h"
#include "minecraft/mod/PackReferences.h"
#include "modplatform/modrinth/Mrpack.h"

class GameCareTest : public QObject
{
    Q_OBJECT

    static void write(const QString& path, const QByteArray& data,
                      const QDateTime& modified = {})
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(data);
        file.flush();
        if (modified.isValid())
        {
            QVERIFY(file.setFileTime(modified,
                                     QFileDevice::FileModificationTime));
        }
    }

    static QByteArray read(const QString& path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private slots:
    void test_worldBackups()
    {
        QTemporaryDir dir;
        const std::atomic_bool cancelled = false;
        const auto now = QDateTime::currentDateTime();
        write(dir.filePath("saves/Monde/level.dat"), "a", now.addDays(-1));
        write(dir.filePath("saves/Monde/region/r.0.0.mca"), "bloc");
        write(dir.filePath("saves/Monde/session.lock"), "x");
        for (int i = 2; i < 6; ++i)
        {
            write(dir.filePath(QString("backups/2020-01-0%1_00-00-00_"
                                       "Monde_anymc.zip")
                                   .arg(i)),
                  "vieux", now.addDays(-10 + i));
        }
        const QString manual =
            dir.filePath("backups/2020-01-01_00-00-00_Monde.zip");
        write(manual, "a moi", now.addDays(-20));
        const QString other =
            dir.filePath("backups/2020-01-01_00-00-00_Monde 2_anymc.zip");
        write(other, "autre", now.addDays(-20));

        QCOMPARE(WorldBackup::createMissing(dir.path(), cancelled).size(), 1);
        const auto backups = WorldBackup::list(dir.path(), "Monde");
        // 3 automatiques gardees, plus celle faite a la main.
        QCOMPARE(backups.size(), 4);
        QVERIFY(QFile::exists(manual));
        QVERIFY(QFile::exists(other));
        QCOMPARE(WorldBackup::list(dir.path()).size(), 5);

        QuaZip zip(backups.first().absoluteFilePath());
        QVERIFY(zip.open(QuaZip::mdUnzip));
        auto names = zip.getFileNameList();
        names.sort();
        QCOMPARE(names, QStringList({ "Monde/level.dat",
                                      "Monde/region/r.0.0.mca" }));
        zip.close();

        // Pas rejoue depuis : rien a refaire.
        QVERIFY(WorldBackup::createMissing(dir.path(), cancelled).isEmpty());
    }

    void test_backupCanBeRestored()
    {
        QTemporaryDir dir;
        const std::atomic_bool cancelled = false;
        QByteArray level;
        // NBT minimal : { Data: { LevelName: "Monde" } }
        const QByteArray nbt = QByteArray::fromHex(
            "0a00000a000444617461080009" "4c6576656c4e616d65" "0005"
            "4d6f6e6465" "0000");
        QVERIFY(GZip::zip(nbt, level));
        write(dir.filePath("saves/Monde/level.dat"), level);
        write(dir.filePath("saves/Monde/region/r.0.0.mca"), "bloc");
        QCOMPARE(WorldBackup::create(dir.path(), "Monde",
                                     WorldBackup::Kind::Manual, cancelled),
                 QString());
        World backup(WorldBackup::list(dir.path(), "Monde").first());
        QVERIFY(backup.isValid());
        QVERIFY(backup.install(dir.filePath("saves")));
        const auto worlds = QDir(dir.filePath("saves"))
                                .entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        QCOMPARE(worlds.size(), 2);
        for (const auto& world : worlds)
        {
            QCOMPARE(read(dir.filePath("saves/" + world + "/region/r.0.0.mca")),
                     QByteArray("bloc"));
        }
    }

    void test_cancelledBackupLeavesNothing()
    {
        QTemporaryDir dir;
        const std::atomic_bool cancelled = true;
        write(dir.filePath("saves/Monde/level.dat"), "a");
        QVERIFY(!WorldBackup::create(dir.path(), "Monde",
                                     WorldBackup::Kind::Manual, cancelled)
                     .isEmpty());
        QVERIFY(QDir(dir.filePath("backups"))
                    .entryList(QDir::Files)
                    .isEmpty());
    }

    void test_explainCrash_data()
    {
        QTest::addColumn<QString>("log");
        QTest::addColumn<QString>("expected");
        QTest::newRow("memoire")
            << "java.lang.OutOfMemoryError: Java heap space" << "mémoire";
        QTest::newRow("dependance absente")
            << " - Mod 'Sodium Extra' (sodium-extra) 0.5.4 requires version "
               "0.5.3 or later of sodium, which is missing!"
            << "Il manque le mod sodium.";
        QTest::newRow("dependance absente, nom complet")
            << " - Mod 'A' (a) 1 requires any version of mod 'Fabric API' "
               "(fabric-api), which is missing!"
            << "Il manque le mod Fabric API.";
        QTest::newRow("mauvaise version")
            << " - Mod 'Iris' (iris) 1.8 requires version 0.6.0 of mod "
               "'Sodium' (sodium), but only the wrong version is present: "
               "0.5.8!"
            << "Le mod Sodium est dans une version qui ne convient pas "
               "(0.5.8)";
        QTest::newRow("fabric loader trop ancien")
            << " - Mod 'Mod Menu' (modmenu) 17.1.0 requires version 0.17.2 or "
               "later of mod 'Fabric Loader' (fabricloader), but only the "
               "wrong version is present: 0.16.14!"
            << "Fabric Loader est trop ancien (0.16.14)";
        QTest::newRow("java")
            << " - Replace 'OpenJDK 64-Bit Server VM' (java) 17 with version "
               "21 or later."
            << "Il faut Java 21.";
        QTest::newRow("mixin")
            << "Mixin apply for mod lithium failed lithium.mixins.json"
            << "Le mod lithium";
        QTest::newRow("pilote")
            << "# C  [nvoglv64.dll+0x1234]" << "pilote";
        QTest::newRow("inconnu") << "[main/INFO]: Stopping!" << "";
    }

    void test_explainCrash()
    {
        QFETCH(QString, log);
        QFETCH(QString, expected);
        const QString text = explainCrash("avant\n" + log + "\napres\n");
        QVERIFY2(expected.isEmpty() ? text.isEmpty() : text.contains(expected),
                 qPrintable(text));
    }

    void test_renamedPackStaysActive()
    {
        QTemporaryDir dir;
        write(dir.filePath("options.txt"),
              "fov:0.0\nresourcePacks:[\"vanilla\",\"file/Theo\\u0027s "
              "v1.zip\",\"file/Theo\\u0027s v1.zip.bak\"]\n");
        write(dir.filePath("config/iris.properties"),
              "shaderPack=BSL v1.zip\nenableShaders=true\n");
        write(dir.filePath("shaderpacks/BSL v1.zip.txt"), "OMBRE=2");

        renamePackReferences(dir.path(), "Theo's v1.zip", "Theo's v2.zip");
        renamePackReferences(dir.path(), "BSL v1.zip", "BSL v2.zip");
        QCOMPARE(read(dir.filePath("options.txt")),
                 QByteArray("fov:0.0\nresourcePacks:[\"vanilla\",\"file/"
                            "Theo\\u0027s v2.zip\",\"file/Theo\\u0027s "
                            "v1.zip.bak\"]\n"));
        QCOMPARE(read(dir.filePath("config/iris.properties")),
                 QByteArray("shaderPack=BSL v2.zip\nenableShaders=true\n"));
        QCOMPARE(read(dir.filePath("shaderpacks/BSL v2.zip.txt")),
                 QByteArray("OMBRE=2"));
    }

    void test_mrpack()
    {
        const QJsonObject version{
            { "files",
              QJsonArray{
                  QJsonObject{ { "filename", "sources.jar" },
                               { "url", "https://cdn.modrinth.com/s" },
                               { "size", 1 },
                               { "hashes", QJsonObject{ { "sha1", "aa" } } } },
                  QJsonObject{ { "filename", "mod.jar" },
                               { "primary", true },
                               { "url", "https://cdn.modrinth.com/m" },
                               { "size", 2 },
                               { "hashes",
                                 QJsonObject{ { "sha1", "bb" } } } } } }
        };
        const auto entry = Mrpack::fileEntry(version, "mods");
        QCOMPARE(entry["path"].toString(), QString("mods/mod.jar"));
        QCOMPARE(Mrpack::fileEntry(version, "mods", "aa")["path"].toString(),
                 QString("mods/sources.jar"));
        QVERIFY(Mrpack::fileEntry(version, "mods", "zz").isEmpty());

        QTemporaryDir dir;
        write(dir.filePath("jeu/config/a.toml"), "x=1");
        const QString target = dir.filePath("pack.mrpack");
        QVERIFY(Mrpack::write(
            target, "Mon pack", { { "minecraft", "1.21.11" } }, { entry },
            dir.filePath("jeu"),
            { QFileInfo(dir.filePath("jeu/config/a.toml")) }));
        QuaZip zip(target);
        QVERIFY(zip.open(QuaZip::mdUnzip));
        QCOMPARE(MMCZip::readFile(&zip, "overrides/config/a.toml").value(),
                 QByteArray("x=1"));
        const auto index =
            QJsonDocument::fromJson(
                MMCZip::readFile(&zip, "modrinth.index.json").value())
                .object();
        QCOMPARE(index["formatVersion"].toInt(), 1);
        QCOMPARE(index["files"].toArray().size(), 1);
    }

    void test_discordStatus()
    {
        QLocalServer server;
        const QString pipe = "anymc-test-" +
                             QString::number(
                                 QCoreApplication::applicationPid());
        QVERIFY(server.listen(pipe));
        DiscordStatus status(nullptr, pipe);

        status.show(QString(), "Instance", "Minecraft");
        QVERIFY(!server.waitForNewConnection(100));

        status.show("123", "Instance", "Minecraft 1.21.11");
        QTRY_VERIFY(server.hasPendingConnections());
        auto* discord = server.nextPendingConnection();
        const auto next = [discord](quint32 opcode) {
            QByteArray data;
            [&]() {
                QTRY_VERIFY(discord->bytesAvailable() > 8);
                QTest::qWait(20);
                data = discord->readAll();
                QCOMPARE(qFromLittleEndian<quint32>(data.constData()), opcode);
                QCOMPARE(qFromLittleEndian<quint32>(data.constData() + 4),
                         quint32(data.size() - 8));
            }();
            return QJsonDocument::fromJson(data.mid(8)).object();
        };
        QCOMPARE(next(0)["client_id"].toString(), QString("123"));
        discord->write("pret");
        const auto frame = next(1);
        QCOMPARE(frame["cmd"].toString(), QString("SET_ACTIVITY"));
        QCOMPARE(frame["args"]
                     .toObject()["activity"]
                     .toObject()["state"]
                     .toString(),
                 QString("Minecraft 1.21.11"));
        status.clear();
        QTRY_COMPARE(discord->state(), QLocalSocket::UnconnectedState);
    }
};

QTEST_GUILESS_MAIN(GameCareTest)

#include "GameCare_test.moc"
