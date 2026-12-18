/* AnyMC Launcher — tests du catalogue de paquets. */
#pragma once

#include <QByteArray>
#include <QObject>

class PackCatalogTest : public QObject
{
    Q_OBJECT

private slots:
    static QByteArray validCatalog();

    void test_validCatalog_parsed();
    void test_invalidJson_rejected();
    void test_missingPacksField_rejected();
    void test_entryWithMissingField_rejected();
    void test_insecureUrl_rejected();
    void test_unsupportedLoader_rejected();
    void test_unknownPackageType_rejected();
    void test_instancePackage_parsed();
    void test_emptyPackList_rejected();
    void test_urlChecks();
    void test_packageTypeChecks();
};