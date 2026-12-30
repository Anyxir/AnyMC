/* AnyMC Launcher — tests du catalogue des réglages globaux. */
#pragma once

#include <QObject>
#include <QMap>
#include <QStringList>

class SettingsCatalogTest : public QObject
{
    Q_OBJECT

private slots:
    void test_catalogCoversTenPages();
    void test_pageIdsMatchSettingsPages();
    void test_keysRegisteredByApplication();
    void test_defaultsMatchApplication();
    void test_persistenceSetGetReload();
    void test_pageOptionBaseline();

private:
    /* Clés semées dans l'INI de test : leur valeur lue n'est pas le défaut. */
    static QStringList seededKeys();

    /* Baseline propriétaire : chaque option visible des 10 pages, par page.
     * Toute clé liée par une page hors de cette liste (ou catalogue en trop)
     * fait échouer le test — voir test_pageOptionBaseline. */
    static QMap<QString, QStringList> pageOptionsBaseline();
};
