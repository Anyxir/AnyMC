/* AnyMC Launcher — tests des requêtes pures sur les instances. */
#include "InstanceFilterTest.h"

#include <QTest>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "ui/instanceview/InstanceMeta.h"
#include "ui/instanceview/InstanceQuery.h"

namespace
{
InstanceQuery::Entry makeEntry(const QString& id, const QString& name,
                               const QString& group = QString(),
                               const QString& version = QString(),
                               const QString& loader = QString(),
                               qint64 lastLaunch = -1)
{
    InstanceQuery::Entry entry;
    entry.id = id;
    entry.name = name;
    entry.group = group;
    entry.version = version;
    entry.loader = loader;
    entry.lastLaunch = lastLaunch;
    return entry;
}

QStringList namesOf(const QList<InstanceQuery::Entry>& entries)
{
    QStringList names;
    for (const auto& entry : entries)
    {
        names << entry.name;
    }
    return names;
}
}  // namespace

void InstanceFilterTest::test_matchesEmptyTerm_returnsAll()
{
    const auto entry = makeEntry("inst-1", QStringLiteral("Fabulous Pack"));
    QVERIFY(InstanceQuery::matches(entry, QString()));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("   ")));
}

void InstanceFilterTest::test_matchesName_caseInsensitive()
{
    const auto entry = makeEntry("inst-1", QStringLiteral("Fabulous Pack"));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("fabulous")));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("PACK")));
    QVERIFY(!InstanceQuery::matches(entry, QStringLiteral("vanilla")));
}

void InstanceFilterTest::test_matchesGroup()
{
    const auto entry =
        makeEntry("inst-1", QStringLiteral("Pack"), QStringLiteral("Adventure"));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("adventure")));
}

void InstanceFilterTest::test_matchesId()
{
    const auto entry = makeEntry("instance-42", QStringLiteral("Pack"));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("42")));
}

void InstanceFilterTest::test_matchesTrimsTerm()
{
    const auto entry = makeEntry("inst-1", QStringLiteral("Fabulous Pack"));
    QVERIFY(InstanceQuery::matches(entry, QStringLiteral("  fabulous  ")));
}

void InstanceFilterTest::test_queryFiltersByTerm()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("a", QStringLiteral("Alpha Pack")),
        makeEntry("b", QStringLiteral("Beta Pack")),
        makeEntry("c", QStringLiteral("Gamma Pack"), QStringLiteral("Beta")),
    };

    const auto result =
        InstanceQuery::query(entries, QStringLiteral("beta"), {}, InstanceQuery::SortMode::Name);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("Beta Pack"), QStringLiteral("Gamma Pack") }));
}

void InstanceFilterTest::test_queryFiltersByLoader()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("a", QStringLiteral("Fabric Pack"), QString(), QString(),
                  QStringLiteral("Fabric")),
        makeEntry("b", QStringLiteral("Forge Pack"), QString(), QString(),
                  QStringLiteral("Forge")),
        makeEntry("c", QStringLiteral("Vanilla Pack")),
    };

    const auto fabricOnly = InstanceQuery::query(
        entries, QString(), { QStringLiteral("fabric") }, InstanceQuery::SortMode::Name);
    QCOMPARE(namesOf(fabricOnly), QStringList({ QStringLiteral("Fabric Pack") }));

    const auto all = InstanceQuery::query(entries, QString(), {},
                                          InstanceQuery::SortMode::Name);
    QCOMPARE(all.size(), 3);
}

void InstanceFilterTest::test_querySortsNameNaturally()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("c", QStringLiteral("Modpack 10")),
        makeEntry("a", QStringLiteral("Modpack 2")),
        makeEntry("b", QStringLiteral("alpha pack")),
    };

    const auto result =
        InstanceQuery::query(entries, QString(), {}, InstanceQuery::SortMode::Name);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("alpha pack"), QStringLiteral("Modpack 2"),
                           QStringLiteral("Modpack 10") }));
}

void InstanceFilterTest::test_querySortsLastLaunchDescending()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("a", QStringLiteral("Old"), QString(), QString(), QString(), 100),
        makeEntry("b", QStringLiteral("Recent"), QString(), QString(), QString(), 300),
        makeEntry("c", QStringLiteral("Middle"), QString(), QString(), QString(), 200),
    };

    const auto result = InstanceQuery::query(entries, QString(), {},
                                             InstanceQuery::SortMode::LastLaunch);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("Recent"), QStringLiteral("Middle"),
                           QStringLiteral("Old") }));
}

void InstanceFilterTest::test_querySortsVersionNaturally()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("a", QStringLiteral("A"), QString(), QStringLiteral("1.21.0")),
        makeEntry("b", QStringLiteral("B"), QString(), QStringLiteral("1.20.1")),
        makeEntry("c", QStringLiteral("C"), QString(), QStringLiteral("1.9")),
    };

    const auto result =
        InstanceQuery::query(entries, QString(), {}, InstanceQuery::SortMode::Version);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("C"), QStringLiteral("B"),
                           QStringLiteral("A") }));
}

void InstanceFilterTest::test_queryGroupsFirst()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("b1", QStringLiteral("Zebra"), QStringLiteral("B")),
        makeEntry("a1", QStringLiteral("Mango"), QStringLiteral("A")),
        makeEntry("b2", QStringLiteral("Apple"), QStringLiteral("B")),
    };

    const auto result =
        InstanceQuery::query(entries, QString(), {}, InstanceQuery::SortMode::Name);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("Mango"), QStringLiteral("Apple"),
                           QStringLiteral("Zebra") }));
}

void InstanceFilterTest::test_modeFromString_mapsSettingsValues()
{
    using InstanceQuery::SortMode;
    QCOMPARE(int(InstanceQuery::modeFromString(QStringLiteral("Name"))), int(SortMode::Name));
    QCOMPARE(int(InstanceQuery::modeFromString(QStringLiteral("LastLaunch"))),
             int(SortMode::LastLaunch));
    QCOMPARE(int(InstanceQuery::modeFromString(QStringLiteral("Version"))),
             int(SortMode::Version));
    QCOMPARE(int(InstanceQuery::modeFromString(QStringLiteral("Size"))), int(SortMode::Size));
    // Valeur absente ou inconnue : repli sur le tri par nom (comme avant).
    QCOMPARE(int(InstanceQuery::modeFromString(QString())), int(SortMode::Name));
    QCOMPARE(int(InstanceQuery::modeFromString(QStringLiteral("garbage"))),
             int(SortMode::Name));
}

void InstanceFilterTest::test_modeToString_roundTrips()
{
    using InstanceQuery::SortMode;
    QCOMPARE(InstanceQuery::modeToString(SortMode::Name), QStringLiteral("Name"));
    QCOMPARE(InstanceQuery::modeToString(SortMode::LastLaunch), QStringLiteral("LastLaunch"));
    QCOMPARE(InstanceQuery::modeToString(SortMode::Version), QStringLiteral("Version"));
    QCOMPARE(InstanceQuery::modeToString(SortMode::Size), QStringLiteral("Size"));
    QCOMPARE(int(InstanceQuery::modeFromString(InstanceQuery::modeToString(SortMode::Size))),
             int(SortMode::Size));
}

void InstanceFilterTest::test_querySortsSizeDescending()
{
    auto big = makeEntry("a", QStringLiteral("Big"));
    big.size = 2000;
    auto small = makeEntry("b", QStringLiteral("Small"));
    small.size = 500;
    auto mid = makeEntry("c", QStringLiteral("Mid"));
    mid.size = 1000;

    const auto result = InstanceQuery::query({ big, small, mid }, QString(), {},
                                             InstanceQuery::SortMode::Size);

    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("Big"), QStringLiteral("Mid"),
                           QStringLiteral("Small") }));
}

void InstanceFilterTest::test_querySortsSizeFallsBackToName()
{
    // Tailles inconnues (-1) ou egales : on retombe sur l ordre naturel des noms.
    auto unknownA = makeEntry("a", QStringLiteral("Zebra"));
    unknownA.size = -1;
    auto unknownB = makeEntry("b", QStringLiteral("Alpha"));
    unknownB.size = -1;
    auto sameA = makeEntry("c", QStringLiteral("Beta"));
    sameA.size = 42;
    auto sameB = makeEntry("d", QStringLiteral("Omega"));
    sameB.size = 42;

    const auto result = InstanceQuery::query({ unknownA, unknownB, sameA, sameB },
                                             QString(), {}, InstanceQuery::SortMode::Size);

    // Tailles connues d'abord (egales -> nom), inconnues (-1) en dernier.
    QCOMPARE(namesOf(result),
             QStringList({ QStringLiteral("Beta"), QStringLiteral("Omega"),
                           QStringLiteral("Alpha"), QStringLiteral("Zebra") }));
}

void InstanceFilterTest::test_availableLoaders_listsPresentLoadersSorted()
{
    const QList<InstanceQuery::Entry> entries = {
        makeEntry("a", QStringLiteral("One"), QString(), QString(), QStringLiteral("fabric")),
        makeEntry("b", QStringLiteral("Two"), QString(), QString(), QStringLiteral("Forge")),
        makeEntry("c", QStringLiteral("Three")),  // sans chargeur : ignore
        makeEntry("d", QStringLiteral("Four"), QString(), QString(), QStringLiteral("FABRIC")),
        makeEntry("e", QStringLiteral("Five"), QString(), QString(),
                  QStringLiteral("NeoForge")),
    };

    const auto loaders = InstanceQuery::availableLoaders(entries);

    QCOMPARE(loaders, QList<QString>({ QStringLiteral("fabric"), QStringLiteral("Forge"),
                                       QStringLiteral("NeoForge") }));
}

void InstanceFilterTest::test_anyLoaderMatches_caseInsensitive()
{
    QVERIFY(InstanceQuery::anyLoaderMatches({ QStringLiteral("Fabric") },
                                            QStringLiteral("fabric")));
    QVERIFY(!InstanceQuery::anyLoaderMatches({ QStringLiteral("Fabric") },
                                             QStringLiteral("Forge")));
    QVERIFY(InstanceQuery::anyLoaderMatches({ QStringLiteral("Forge"), QStringLiteral("Quilt") },
                                            QStringLiteral("quilt")));
    // Filtre vide (Tous) : tout passe.
    QVERIFY(InstanceQuery::anyLoaderMatches({}, QString()));
    QVERIFY(InstanceQuery::anyLoaderMatches({ QStringLiteral("Fabric") }, QString()));
}

void InstanceFilterTest::test_directorySize_sumsRecursively()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    auto write = [&dir](const QString& relative, int bytes) {
        const QString path = dir.path() + QLatin1Char('/') + relative;
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
        {
            return false;
        }
        const bool ok = file.write(QByteArray(bytes, 'x')) == bytes;
        file.close();
        return ok;
    };

    QVERIFY(write(QStringLiteral("a.bin"), 100));
    QVERIFY(write(QStringLiteral("sub/b.bin"), 250));

    QCOMPARE(InstanceMeta::directorySize(dir.path()), qint64(350));
}

void InstanceFilterTest::test_directorySize_missingRoot_isZero()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QCOMPARE(InstanceMeta::directorySize(dir.path() + QStringLiteral("/absent")),
             qint64(0));
    QCOMPARE(InstanceMeta::directorySize(QString()), qint64(0));
}

QTEST_GUILESS_MAIN(InstanceFilterTest)
