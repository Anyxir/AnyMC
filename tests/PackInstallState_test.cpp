/* AnyMC Launcher — tests du suivi des installations de paquets. */
#include "PackInstallStateTest.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "anypacks/PackInstallState.h"
#include "settings/INISettingsObject.h"

void PackInstallStateTest::initTestCase()
{
    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "dossier temporaire indisponible");
    m_settingsPath = QDir::toNativeSeparators(dir.path() + "/settings.cfg");
    // laisse le dossier survivre au test : on le supprime dans cleanupTestCase
    dir.setAutoRemove(false);
    m_settings = std::make_shared<INISettingsObject>(m_settingsPath);
}

void PackInstallStateTest::cleanupTestCase()
{
    m_settings.reset();
    QFile::remove(m_settingsPath);
    QDir().rmpath(QFileInfo(m_settingsPath).absolutePath());
}

void PackInstallStateTest::test_recordAndRead()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("anyxir-1.21.11", "1.0.2", "instance-7");
    QCOMPARE(state.installedVersion("anyxir-1.21.11"), QString("1.0.2"));
    QCOMPARE(state.instanceId("anyxir-1.21.11"), QString("instance-7"));
}

void PackInstallStateTest::test_statusNotInstalled()
{
    AnyMC::PackInstallState state(m_settings);
    QCOMPARE(state.statusFor("jamais-vu", "1.0.2"), AnyMC::PackInstallState::Status::NotInstalled);
}

void PackInstallStateTest::test_statusInstalled()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("anyxir-26.3", "1.0.2", "instance-8");
    QCOMPARE(state.statusFor("anyxir-26.3", "1.0.2"), AnyMC::PackInstallState::Status::Installed);
}

void PackInstallStateTest::test_statusUpdateAvailable()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("anyxir-26.3", "1.0.1", "instance-8");
    QCOMPARE(state.statusFor("anyxir-26.3", "1.0.2"), AnyMC::PackInstallState::Status::UpdateAvailable);
    QCOMPARE(state.installedVersion("anyxir-26.3"), QString("1.0.1"));
}

void PackInstallStateTest::test_forget()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("anyxir-26.3", "1.0.1", "instance-8");
    state.forget("anyxir-26.3");
    QVERIFY(state.installedVersion("anyxir-26.3").isEmpty());
    QCOMPARE(state.statusFor("anyxir-26.3", "1.0.2"), AnyMC::PackInstallState::Status::NotInstalled);
}

void PackInstallStateTest::test_overwrite()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("anyxir-1.21.11", "1.0.1", "instance-1");
    state.record("anyxir-1.21.11", "1.0.2", "instance-2");
    QCOMPARE(state.installedVersion("anyxir-1.21.11"), QString("1.0.2"));
    QCOMPARE(state.instanceId("anyxir-1.21.11"), QString("instance-2"));
}

void PackInstallStateTest::test_corruptedStorage_ignored()
{
    {
        AnyMC::PackInstallState state(m_settings);
        state.record("anyxir-1.21.11", "1.0.0", "instance-x");
    }
    // cle corrompue a la main : la lecture doit rester sure
    m_settings->set("AnyMCPackInstalls", "ceci n'est pas du json");
    AnyMC::PackInstallState state(m_settings);
    QVERIFY(state.installedVersion("anyxir-1.21.11").isEmpty());
    // et l ecriture reprend sur une base saine
    state.record("anyxir-1.21.11", "1.0.1", "instance-y");
    QCOMPARE(state.installedVersion("anyxir-1.21.11"), QString("1.0.1"));
}

void PackInstallStateTest::test_emptyPackId_ignored()
{
    AnyMC::PackInstallState state(m_settings);
    state.record("", "1.0.0", "instance-y");
    QVERIFY(state.installedVersion("").isEmpty());
}

QTEST_GUILESS_MAIN(PackInstallStateTest)