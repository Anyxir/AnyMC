/* AnyMC Launcher — tests d'installation d'instance complete. */
#pragma once

#include <QObject>
#include <QString>

class AnyMCPackInstanceInstallerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void test_fullInstance_installed();
    void test_cachesAndPersonalData_removed();
    void test_instanceConfig_sanitized();
    void test_archiveWithoutConfig_rejected();
    void test_folderAlreadyExists_rejected();
    void test_hostilePaths_neverExtracted();
    void test_instanceConfigWithoutJava_keptIntact();
    void test_nothingLeftAfterFailure();

    /*! Test d integration lourd : active seulement si la variable
     *  d environnement ANYMC_E2E_INSTANCE_ARCHIVE pointe vers une vraie
     *  archive d instance. Ignore (skip) sinon. */
    void test_realArchive_optional();

private:
    QString m_tempDir;
    QString m_instancesDir;
    QString m_archivePath;

    void makeArchive(const QString& zipPath, const QString& instanceCfg, bool withJunk, bool withHostile);
};