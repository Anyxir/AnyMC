/* AnyMC Launcher — tests du suivi des installations de paquets. */
#pragma once

#include <QObject>
#include <QString>

class SettingsObject;

class PackInstallStateTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    void test_recordAndRead();
    void test_statusNotInstalled();
    void test_statusInstalled();
    void test_statusUpdateAvailable();
    void test_forget();
    void test_overwrite();
    void test_corruptedStorage_ignored();
    void test_emptyPackId_ignored();

private:
    QString m_settingsPath;
    std::shared_ptr<SettingsObject> m_settings;
};