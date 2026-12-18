/* AnyMC Launcher — tests du catalogue des réglages globaux.
 *
 * Le constructeur d'Application ouvre la fenêtre principale : le test crée
 * donc un vrai Application isolé (--dir vers un dossier propre à côté de
 * l'exécutable) plutôt que d'instancier les pages une par une.
 */
#include "SettingsCatalogTest.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QTest>

#include "Application.h"
#include "BuildConfig.h"
#include "settings/INISettingsObject.h"
#include "settings/SettingsCatalog.h"
#include "ui/pages/BasePage.h"
#include "ui/pages/BasePageProvider.h"

namespace
{
enum class ValueKind
{
    Bool,
    Number,
    Text
};

ValueKind kindOf(const QVariant& defaultValue)
{
    if (!defaultValue.isValid())
    {
        // Défaut vide type MCEditPath : la valeur se comporte comme un texte.
        return ValueKind::Text;
    }
    switch (defaultValue.typeId())
    {
        case QMetaType::Bool:
            return ValueKind::Bool;
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
        case QMetaType::Short:
        case QMetaType::UShort:
        case QMetaType::Long:
        case QMetaType::ULong:
        case QMetaType::SChar:
        case QMetaType::UChar:
            return ValueKind::Number;
        default:
            return ValueKind::Text;
    }
}

/* Valeur d'essai différente du défaut, du bon type. */
QVariant testValueFor(const QVariant& defaultValue)
{
    switch (kindOf(defaultValue))
    {
        case ValueKind::Bool:
            return QVariant(!defaultValue.toBool());
        case ValueKind::Number:
            return QVariant(defaultValue.toLongLong() + 7);
        case ValueKind::Text:
            return QVariant(defaultValue.toString() + QStringLiteral("-test"));
    }
    return QVariant();
}
}  // namespace

QStringList SettingsCatalogTest::seededKeys()
{
    return { QStringLiteral("Language"),
             QStringLiteral("FlameKeyShouldBeFetchedOnStartup") };
}

void SettingsCatalogTest::test_catalogCoversTenPages()
{
    const QStringList pages = SettingsCatalog::pageIds();
    QCOMPARE(pages.size(), 10);

    const QStringList expected = {
        QStringLiteral("launcher-settings"), QStringLiteral("minecraft-settings"),
        QStringLiteral("java-settings"),     QStringLiteral("language-settings"),
        QStringLiteral("custom-commands"),   QStringLiteral("proxy-settings"),
        QStringLiteral("external-tools"),    QStringLiteral("accounts"),
        QStringLiteral("apis"),              QStringLiteral("anymc-options")
    };
    for (const QString& id : expected)
    {
        QVERIFY2(pages.contains(id), qPrintable(id));
    }

    QVERIFY(!SettingsCatalog::settings().isEmpty());
    for (const auto& entry : SettingsCatalog::settings())
    {
        QVERIFY2(pages.contains(entry.pageId),
                 qPrintable(QStringLiteral("page inconnue pour %1").arg(entry.key)));
        QVERIFY(!entry.key.isEmpty());
    }
}

void SettingsCatalogTest::test_pageIdsMatchSettingsPages()
{
    auto provider = APPLICATION->globalSettingsProvider();
    QVERIFY(provider);

    const auto pages = provider->getPages();
    QStringList ids;
    for (BasePage* page : pages)
    {
        ids << page->id();
        delete page;
    }
    QCOMPARE(ids.size(), 10);

    const QStringList catalogPages = SettingsCatalog::pageIds();
    for (const QString& id : catalogPages)
    {
        QVERIFY2(ids.contains(id),
                 qPrintable(QStringLiteral("page catalogue absente : %1").arg(id)));
    }
    for (const QString& id : ids)
    {
        QVERIFY2(catalogPages.contains(id),
                 qPrintable(QStringLiteral("page Application absente du catalogue : %1")
                                .arg(id)));
    }
}

void SettingsCatalogTest::test_keysRegisteredByApplication()
{
    auto settings = APPLICATION->settings();
    QVERIFY(settings);
    for (const auto& entry : SettingsCatalog::settings())
    {
        QVERIFY2(settings->contains(entry.key),
                 qPrintable(QStringLiteral("clé non enregistrée : %1").arg(entry.key)));
    }
}

void SettingsCatalogTest::test_defaultsMatchApplication()
{
    auto settings = APPLICATION->settings();
    QVERIFY(settings);
    const QStringList seeded = seededKeys();
    for (const auto& entry : SettingsCatalog::settings())
    {
        if (seeded.contains(entry.key))
        {
            // Semé dans l'INI de test : la valeur lue n'est pas le défaut.
            continue;
        }
        const QVariant actual = settings->get(entry.key);
        QVERIFY2(actual == entry.defaultValue,
                 qPrintable(QStringLiteral("clé %1 : défaut attendu [%2], obtenu [%3]")
                                .arg(entry.key, entry.defaultValue.toString(),
                                     actual.toString())));
    }
}

void SettingsCatalogTest::test_persistenceSetGetReload()
{
    auto settings = APPLICATION->settings();
    QVERIFY(settings);
    const QString path =
        QDir::currentPath() + QLatin1Char('/') + BuildConfig.LAUNCHER_CONFIGFILE;

    QHash<QString, QVariant> written;
    for (const auto& entry : SettingsCatalog::settings())
    {
        const QVariant value = testValueFor(entry.defaultValue);
        QVERIFY2(settings->set(entry.key, value),
                 qPrintable(QStringLiteral("set impossible : %1").arg(entry.key)));
        written.insert(entry.key, value);
    }

    // Relecture depuis le fichier avec un objet frais.
    INISettingsObject reloaded(path);
    SettingsCatalog::registerInto(reloaded);

    for (const auto& entry : SettingsCatalog::settings())
    {
        const QVariant stored = reloaded.get(entry.key);
        const QVariant expected = written.value(entry.key);
        bool ok = false;
        switch (kindOf(entry.defaultValue))
        {
            case ValueKind::Bool:
                ok = stored.toBool() == expected.toBool();
                break;
            case ValueKind::Number:
                ok = stored.toLongLong() == expected.toLongLong();
                break;
            case ValueKind::Text:
                ok = stored.toString() == expected.toString();
                break;
        }
        QVERIFY2(ok,
                 qPrintable(QStringLiteral("rechargement %1 : attendu [%2], obtenu [%3]")
                                .arg(entry.key, expected.toString(),
                                     stored.toString())));
    }
}

QMap<QString, QStringList> SettingsCatalogTest::pageOptionsBaseline()
{
    // Audité page par page : chaque clé que les widgets des 10 pages
    // lisent/écrivent (opened()/apply()), extraite des get/set réels.
    return {
        { QStringLiteral("launcher-settings"),
          { QStringLiteral("UpdateChannel"),         QStringLiteral("AutoUpdate"),
            QStringLiteral("IconTheme"),             QStringLiteral("ApplicationTheme"),
            QStringLiteral("MenuBarInsteadOfToolBar"), QStringLiteral("ConsoleFont"),
            QStringLiteral("ConsoleFontSize"),       QStringLiteral("ConsoleMaxLines"),
            QStringLiteral("ConsoleOverflowStop"),   QStringLiteral("ShowConsole"),
            QStringLiteral("AutoCloseConsole"),      QStringLiteral("ShowConsoleOnError"),
            QStringLiteral("InstanceDir"),           QStringLiteral("CentralModsDir"),
            QStringLiteral("IconsDir"),              QStringLiteral("InstSortMode"),
            QStringLiteral("ModMetadataDisabled"),   QStringLiteral("DefaultModPlatform"),
            QStringLiteral("IgnoreNonModrinthDownloadsWarning"),
            QStringLiteral("CatStyle"),              QStringLiteral("CatPosition"),
            QStringLiteral("ShowCatButton") } },
        { QStringLiteral("minecraft-settings"),
          { QStringLiteral("LaunchMaximized"),       QStringLiteral("MinecraftWinWidth"),
            QStringLiteral("MinecraftWinHeight"),    QStringLiteral("UseNativeOpenAL"),
            QStringLiteral("UseNativeGLFW"),         QStringLiteral("EnableFeralGamemode"),
            QStringLiteral("EnableMangoHud"),        QStringLiteral("UseDiscreteGpu"),
            QStringLiteral("ShowGameTime"),          QStringLiteral("ShowGlobalGameTime"),
            QStringLiteral("RecordGameTime"),        QStringLiteral("CloseAfterLaunch"),
            QStringLiteral("QuitAfterGameStop"),     QStringLiteral("UseLoki") } },
        { QStringLiteral("java-settings"),
          { QStringLiteral("MinMemAlloc"),           QStringLiteral("MaxMemAlloc"),
            QStringLiteral("PermGen"),               QStringLiteral("JavaPath"),
            QStringLiteral("JvmArgs"),               QStringLiteral("IgnoreJavaCompatibility"),
            QStringLiteral("IgnoreJavaWizard"),      QStringLiteral("AutomaticJava"),
            QStringLiteral("AutomaticJavaProvider") } },
        { QStringLiteral("language-settings"),
          { QStringLiteral("Language") } },
        { QStringLiteral("custom-commands"),
          { QStringLiteral("PreLaunchCommand"),      QStringLiteral("WrapperCommand"),
            QStringLiteral("PostExitCommand") } },
        { QStringLiteral("proxy-settings"),
          { QStringLiteral("ProxyType"),             QStringLiteral("ProxyAddr"),
            QStringLiteral("ProxyPort"),             QStringLiteral("ProxyUser"),
            QStringLiteral("ProxyPass") } },
        { QStringLiteral("external-tools"),
          { QStringLiteral("JProfilerPath"),         QStringLiteral("JVisualVMPath"),
            QStringLiteral("MCEditPath"),            QStringLiteral("JsonEditor") } },
        // accounts : aucune option INI propre à la page (liste des comptes).
        { QStringLiteral("accounts"), {} },
        { QStringLiteral("apis"),
          { QStringLiteral("PastebinType"),          QStringLiteral("PastebinCustomAPIBase"),
            QStringLiteral("MSAClientIDOverride"),   QStringLiteral("MetaURLOverride"),
            QStringLiteral("FlameKeyOverride"),      QStringLiteral("UserAgentOverride"),
            QStringLiteral("ModrinthToken") } },
        { QStringLiteral("anymc-options"),
          { QStringLiteral("SelectedInstance") } },
    };
}

void SettingsCatalogTest::test_pageOptionBaseline()
{
    const auto baseline = pageOptionsBaseline();
    QCOMPARE(baseline.size(), 10);

    int total = 0;
    for (auto it = baseline.constBegin(); it != baseline.constEnd(); ++it)
    {
        const auto entries = SettingsCatalog::settingsForPage(it.key());
        QStringList actual;
        for (const auto& entry : entries)
        {
            actual << entry.key;
        }
        actual.sort();
        QStringList expected = it.value();
        expected.sort();
        QCOMPARE(actual, expected);
        total += expected.size();
    }

    // Le catalogue ne doit contenir aucune option hors baseline.
    QCOMPARE(SettingsCatalog::settings().size(), total);
}

int main(int /*argc*/, char* argv[])
{
    // Données à côté de l'exécutable : MainWindow refuse une instance sous
    // %TEMP% (boîte de dialogue modale qui bloquerait le test).
    const QString exeDir =
        QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath();
    const QString dataDir = exeDir + QStringLiteral("/SettingsCatalog_data");

    if (QDir(dataDir).exists() && !QDir(dataDir).removeRecursively())
    {
        qWarning("SettingsCatalog_test: impossible de nettoyer %s",
                 qPrintable(dataDir));
        return 1;
    }
    if (!QDir().mkpath(dataDir))
    {
        qWarning("SettingsCatalog_test: impossible de créer %s",
                 qPrintable(dataDir));
        return 1;
    }

    // Graines : sautent l'assistant de langue et la question CurseForge.
    {
        QFile ini(dataDir + QLatin1Char('/') + BuildConfig.LAUNCHER_CONFIGFILE);
        if (!ini.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            qWarning("SettingsCatalog_test: impossible d'écrire l'INI de test");
            return 1;
        }
        ini.write("Language=en\n");
        ini.write("FlameKeyShouldBeFetchedOnStartup=false\n");
        ini.close();
    }

    QByteArray arg0 = argv[0];
    QByteArray argDir = "--dir";
    QByteArray argPath = QDir::toNativeSeparators(dataDir).toUtf8();
    char* appArgv[] = { arg0.data(), argDir.data(), argPath.data() };
    int appArgc = 3;

    int status = 1;
    {
        Application app(appArgc, appArgv);
        if (app.status() != Application::Initialized)
        {
            qWarning("SettingsCatalog_test: Application non initialisée (statut %d)",
                     static_cast<int>(app.status()));
            return 1;
        }
        SettingsCatalogTest test;
        char* testArgv[] = { arg0.data() };
        status = QTest::qExec(&test, 1, testArgv);
    }
    return status;
}
