/* AnyMC Launcher — tests du catalogue de paquets. */
#include "PackCatalogTest.h"

#include <QTest>

#include "anypacks/PackCatalog.h"

QByteArray PackCatalogTest::validCatalog()
{
    return QByteArray(R"({
        "schemaVersion": 1,
        "catalogVersion": "1.0.1",
        "packs": [
            {
                "id": "anyxir-1.21.11",
                "name": "Anyxir's Modpack",
                "description": "Collection de mods Fabric pour Minecraft 1.21.11.",
                "minecraftVersion": "1.21.11",
                "loader": "fabric",
                "loaderVersion": null,
                "packageType": "mods-only",
                "version": "1.0.1",
                "fileName": "Anyxir-Modpack-1.21.11-v1.0.1.zip",
                "downloadUrl": "https://github.com/Anyxir/AnyMC-Packs/releases/download/v1.0.1/Anyxir-Modpack-1.21.11-v1.0.1.zip",
                "sha256": "a8596d6b478927f9f4ccd7d3ec135a4a0aa52475e3a61d9402f6dd4d3160f3ef",
                "sizeBytes": 80852470
            },
            {
                "id": "anyxir-26.3",
                "name": "Anyxir's Modpack",
                "description": "Collection de mods Fabric pour Minecraft 26.3.",
                "minecraftVersion": "26.3",
                "loader": "fabric",
                "packageType": "mods-only",
                "version": "1.0.0",
                "fileName": "Anyxir-Modpack-26.3-v1.0.0.zip",
                "downloadUrl": "https://github.com/Anyxir/AnyMC-Packs/releases/download/v1.0.0/Anyxir-Modpack-26.3-v1.0.0.zip",
                "sha256": "16eda4f773b7e68cfb70b3c847ca878efbb35a4052b682cfb26058fd90d5b9e9",
                "sizeBytes": 73483464
            }
        ]
    })");
}

void PackCatalogTest::test_validCatalog_parsed()
{
    QString error;
    const auto packs = AnyMC::parseCatalog(validCatalog(), error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(packs.size(), 2);
    QCOMPARE(packs[0].id, QString("anyxir-1.21.11"));
    QCOMPARE(packs[0].minecraftVersion, QString("1.21.11"));
    QCOMPARE(packs[0].loader, QString("fabric"));
    QVERIFY(packs[0].loaderVersion.isEmpty());  // champ absent => le launcher decide
    QCOMPARE(packs[0].packageType, QString("mods-only"));
    QCOMPARE(packs[0].sizeBytes, qint64(80852470));
    QCOMPARE(packs[1].id, QString("anyxir-26.3"));
}

void PackCatalogTest::test_invalidJson_rejected()
{
    QString error;
    QVERIFY(AnyMC::parseCatalog(QByteArray("{ ceci n'est pas du json"), error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_missingPacksField_rejected()
{
    QString error;
    QVERIFY(AnyMC::parseCatalog(QByteArray(R"({"schemaVersion": 1})"), error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_entryWithMissingField_rejected()
{
    QString error;
    const auto data = QByteArray(R"({"packs": [{"id": "x", "name": "x", "minecraftVersion": "1.21.11",
                                 "loader": "fabric", "packageType": "mods-only", "version": "1.0.0",
                                 "fileName": "x.zip", "downloadUrl": "https://example.org/x.zip"}]})");
    QVERIFY(AnyMC::parseCatalog(data, error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_insecureUrl_rejected()
{
    QString error;
    auto data = validCatalog();
    data.replace("https://github.com/Anyxir", "http://github.com/Anyxir");
    QVERIFY(AnyMC::parseCatalog(data, error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_unsupportedLoader_rejected()
{
    QString error;
    auto data = validCatalog();
    data.replace("\"loader\": \"fabric\"", "\"loader\": \"forge\"");
    QVERIFY(AnyMC::parseCatalog(data, error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_emptyPackList_rejected()
{
    QString error;
    QVERIFY(AnyMC::parseCatalog(QByteArray(R"({"packs": []})"), error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_unknownPackageType_rejected()
{
    // Un type inconnu fait echouer tout le catalogue : on ne devine pas.
    QString error;
    auto data = validCatalog();
    data.replace("\"packageType\": \"mods-only\"", "\"packageType\": \"full-instance\"");
    QVERIFY(AnyMC::parseCatalog(data, error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void PackCatalogTest::test_instancePackage_parsed()
{
    QString error;
    const auto data = QByteArray(R"({
        "packs": [
            {
                "id": "anyxir-1.21.11",
                "name": "Anyxir",
                "description": "Instance complete.",
                "minecraftVersion": "1.21.11",
                "loader": "fabric",
                "packageType": "instance",
                "version": "1.0.2",
                "fileName": "Anyxir-Instance-1.21.11-v1.0.2.zip",
                "downloadUrl": "https://github.com/Anyxir/AnyMC-Packs/releases/download/v1.0.2/Anyxir-Instance-1.21.11-v1.0.2.zip",
                "sha256": "649497b05ba5ee7e8c1f0fd4916b7a2664bb2e78da0b482a9cbc24c1905f70b3",
                "sizeBytes": 659626232
            },
            {
                "id": "anyxir-26.3",
                "name": "Anyxir",
                "minecraftVersion": "26.3",
                "loader": "fabric",
                "packageType": "mods-only",
                "version": "1.0.2",
                "fileName": "x.zip",
                "downloadUrl": "https://example.org/x.zip",
                "sha256": "aa",
                "sizeBytes": 10,
                "minecraftDir": "minecraft"
            }
        ]
    })");
    const auto packs = AnyMC::parseCatalog(data, error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(packs.size(), 2);
    QVERIFY(packs[0].isFullInstance());
    QCOMPARE(packs[0].packageType, QString("instance"));
    // minecraftDir absent => defaut .minecraft
    QCOMPARE(packs[0].minecraftDir, QString(".minecraft"));
    // le paquet mods-only reste reconnu comme tel, et minecraftDir est lu
    QVERIFY(!packs[1].isFullInstance());
    QCOMPARE(packs[1].minecraftDir, QString("minecraft"));
}

void PackCatalogTest::test_packageTypeChecks()
{
    QVERIFY(AnyMC::isSupportedPackageType("mods-only"));
    QVERIFY(AnyMC::isSupportedPackageType("instance"));
    QVERIFY(AnyMC::isSupportedPackageType("INSTANCE"));
    QVERIFY(!AnyMC::isSupportedPackageType("full-instance"));
    QVERIFY(!AnyMC::isSupportedPackageType(""));
    QVERIFY(!AnyMC::isSupportedPackageType("complete"));
}

void PackCatalogTest::test_urlChecks()
{
    QVERIFY(AnyMC::isSafeUrl("https://example.org/file.zip"));
    QVERIFY(!AnyMC::isSafeUrl("http://example.org/file.zip"));
    QVERIFY(!AnyMC::isSafeUrl("ftp://example.org/file.zip"));
    QVERIFY(!AnyMC::isSafeUrl("file:///C:/file.zip"));
    QVERIFY(!AnyMC::isSafeUrl("/relative/path.zip"));
}

QTEST_GUILESS_MAIN(PackCatalogTest)