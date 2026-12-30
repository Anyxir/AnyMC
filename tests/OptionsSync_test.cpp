/* AnyMC Launcher — tests de la synchronisation options.txt. */
#include "OptionsSyncTest.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>

#include <QTest>

#include "anypacks/OptionsSync.h"

using AnyMC::OptionEntry;

static QVector<OptionEntry> entries(QStringList pairs)
{
    QVector<OptionEntry> result;
    for (const auto& pair : pairs)
    {
        const int separator = pair.indexOf('=');
        result.append({pair.left(separator), pair.mid(separator + 1)});
    }
    return result;
}

void OptionsSyncTest::test_readKeepsKeysAndOrder()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath("options.txt");
    QFile file(path);
    QVERIFY(file.open(QFile::WriteOnly | QFile::Text));
    QTextStream out(&file);
    out << "version:5023\n";
    out << "gamma:0.5\n";
    out << "lang:en_us\n";
    out << "maxFps:260\n";
    file.close();

    bool ok = false;
    int version = 0;
    const auto read = AnyMC::readOptions(path, ok, version);
    QVERIFY(ok);
    QCOMPARE(version, 5023);
    QCOMPARE(read.size(), 3);
    QCOMPARE(read[0].key, QString("gamma"));
    QCOMPARE(read[0].value, QString("0.5"));
    QCOMPARE(read[1].key, QString("lang"));
    QCOMPARE(read[2].key, QString("maxFps"));
}

void OptionsSyncTest::test_readVersionIsSeparated()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath("options.txt");
    QFile file(path);
    QVERIFY(file.open(QFile::WriteOnly | QFile::Text));
    QTextStream out(&file);
    out << "version:1\n";
    out << "fov:0.5\n";
    file.close();

    bool ok = false;
    int version = 0;
    const auto read = AnyMC::readOptions(path, ok, version);
    QCOMPARE(version, 1);
    QCOMPARE(read.size(), 1);
    QCOMPARE(read[0].key, QString("fov"));
}

void OptionsSyncTest::test_readMissingFileFails()
{
    QTemporaryDir dir;
    bool ok = true;
    int version = 0;
    const auto read = AnyMC::readOptions(QDir(dir.path()).absoluteFilePath("absent.txt"), ok, version);
    QVERIFY(!ok);
    QVERIFY(read.isEmpty());
}

void OptionsSyncTest::test_writeAndReadRoundTrip()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath("options.txt");
    const auto original = entries(QStringList() << "gamma=0.5"
                                                << "lang=en_us"
                                                << "maxFps=260");

    QVERIFY(AnyMC::writeOptions(path, original, 5023));

    bool ok = false;
    int version = 0;
    const auto read = AnyMC::readOptions(path, ok, version);
    QVERIFY(ok);
    QCOMPARE(version, 5023);
    QCOMPARE(read.size(), original.size());
    for (int i = 0; i < original.size(); ++i)
    {
        QCOMPARE(read[i].key, original[i].key);
        QCOMPARE(read[i].value, original[i].value);
    }
}

void OptionsSyncTest::test_mergeAddsMissingKeysOnly()
{
    const auto current = entries(QStringList() << "gamma=1.0"
                                               << "lang=en_us");
    const auto reference = entries(QStringList() << "gamma=0.5"
                                                 << "lang=fr_fr"
                                                 << "maxFps=260"
                                                 << "renderDistance=12");
    const auto merged = AnyMC::mergeOptions(current, reference);

    QHash<QString, QString> values;
    for (const auto& entry : merged)
    {
        values.insert(entry.key, entry.value);
    }
    QCOMPARE(values["gamma"], QString("1.0"));   // la valeur du jeu gagne
    QCOMPARE(values["lang"], QString("en_us"));  // idem
    QCOMPARE(values["maxFps"], QString("260"));  // ajoute
    QCOMPARE(values["renderDistance"], QString("12"));
    QCOMPARE(merged.size(), 4);
}

void OptionsSyncTest::test_mergeKeepsCurrentValues()
{
    const auto current = entries(QStringList() << "a=1");
    const auto reference = entries(QStringList() << "a=2"
                                                 << "b=3");
    const auto merged = AnyMC::mergeOptions(current, reference);
    QCOMPARE(merged.size(), 2);
    QCOMPARE(merged[0].value, QString("1"));
}

void OptionsSyncTest::test_conflictsDetectDifferencesOnly()
{
    const auto current = entries(QStringList() << "gamma=1.0"
                                               << "lang=en_us"
                                               << "maxFps=260");
    const auto reference = entries(QStringList() << "gamma=0.5"
                                                 << "lang=en_us"
                                                 << "maxFps=100");
    const auto conflicts = AnyMC::conflictingKeys(current, reference);
    QCOMPARE(conflicts.size(), 2);
    QVERIFY(conflicts.contains("gamma"));
    QVERIFY(conflicts.contains("maxFps"));
    QVERIFY(!conflicts.contains("lang"));
}

void OptionsSyncTest::test_historyPathIsTimestamped()
{
    const QString path = AnyMC::historyEntryPath("C:/historique", QDateTime(QDate(2026, 11, 29), QTime(21, 30, 5)));
    QVERIFY(path.endsWith("2026-11-29_21-30-05.txt"));
    QVERIFY(path.startsWith("C:/historique"));
}

QTEST_GUILESS_MAIN(OptionsSyncTest)