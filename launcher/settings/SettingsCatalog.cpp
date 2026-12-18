/* AnyMC Launcher — catalogue des réglages des pages de paramètres. */
#include "SettingsCatalog.h"

#include "BuildConfig.h"
#include "net/PasteUpload.h"
#include "settings/SettingsObject.h"

#include <QFont>
#include <QFontInfo>
#include <QStandardPaths>

namespace
{
/* Même résolution que Application pour la police de la console. */
QString resolvedConsoleFont()
{
    QString defaultMonospace;
#ifdef Q_OS_WIN32
    defaultMonospace = "Courier";
#elif defined(Q_OS_MACOS)
    defaultMonospace = "Menlo";
#else
    defaultMonospace = "Monospace";
#endif
    QFont consoleFont;
    consoleFont.setFamily(defaultMonospace);
    consoleFont.setStyleHint(QFont::Monospace);
    consoleFont.setFixedPitch(true);
    return QFontInfo(consoleFont).family();
}

int defaultConsoleFontSize()
{
#ifdef Q_OS_WIN32
    return 10;
#else
    return 11;
#endif
}

/* Même résolution que JVisualVMFactory::registerSettings. */
QString defaultVisualVmPath()
{
    QString path = QStandardPaths::findExecutable("jvisualvm");
    if (path.isNull())
    {
        path = QStandardPaths::findExecutable("visualvm");
    }
    return path;
}

QList<SettingsCatalog::Entry> buildEntries()
{
    using SettingsCatalog::Entry;
    QList<Entry> entries;
    auto add = [&entries](const char* pageId, const char* key,
                          const QVariant& defaultValue) {
        entries.append(
            Entry{ QString::fromLatin1(pageId), QString::fromLatin1(key),
                   defaultValue });
    };

    // launcher-settings (LauncherPage)
    add("launcher-settings", "UpdateChannel", BuildConfig.VERSION_CHANNEL);
    add("launcher-settings", "AutoUpdate", true);
    add("launcher-settings", "IconTheme", QStringLiteral("anymc"));
    add("launcher-settings", "ApplicationTheme", QStringLiteral("dark"));
    add("launcher-settings", "MenuBarInsteadOfToolBar", false);
    add("launcher-settings", "ConsoleFont", resolvedConsoleFont());
    add("launcher-settings", "ConsoleFontSize", defaultConsoleFontSize());
    add("launcher-settings", "ConsoleMaxLines", 100000);
    add("launcher-settings", "ConsoleOverflowStop", true);
    add("launcher-settings", "ShowConsole", false);
    add("launcher-settings", "AutoCloseConsole", false);
    add("launcher-settings", "ShowConsoleOnError", true);
    add("launcher-settings", "InstanceDir", QStringLiteral("instances"));
    add("launcher-settings", "CentralModsDir", QStringLiteral("mods"));
    add("launcher-settings", "IconsDir", QStringLiteral("icons"));
    add("launcher-settings", "InstSortMode", QStringLiteral("Name"));
    add("launcher-settings", "ModMetadataDisabled", false);
    add("launcher-settings", "DefaultModPlatform", QStringLiteral("modrinth"));
    add("launcher-settings", "IgnoreNonModrinthDownloadsWarning", false);
    add("launcher-settings", "CatStyle", QStringLiteral("BackgroundCat"));
    add("launcher-settings", "CatPosition", QStringLiteral("top right"));
    add("launcher-settings", "ShowCatButton", true);

    // minecraft-settings (MinecraftPage)
    add("minecraft-settings", "LaunchMaximized", false);
    add("minecraft-settings", "MinecraftWinWidth", 854);
    add("minecraft-settings", "MinecraftWinHeight", 480);
    add("minecraft-settings", "UseNativeOpenAL", false);
    add("minecraft-settings", "UseNativeGLFW", false);
    add("minecraft-settings", "EnableFeralGamemode", false);
    add("minecraft-settings", "EnableMangoHud", false);
    add("minecraft-settings", "UseDiscreteGpu", false);
    add("minecraft-settings", "ShowGameTime", true);
    add("minecraft-settings", "ShowGlobalGameTime", true);
    add("minecraft-settings", "RecordGameTime", true);
    add("minecraft-settings", "CloseAfterLaunch", false);
    add("minecraft-settings", "QuitAfterGameStop", false);
    add("minecraft-settings", "UseLoki", false);

    // java-settings (JavaPage)
    add("java-settings", "MinMemAlloc", 512);
    add("java-settings", "MaxMemAlloc", 4096);
    add("java-settings", "PermGen", 128);
    add("java-settings", "JavaPath", QString());
    add("java-settings", "JvmArgs", QString());
    add("java-settings", "IgnoreJavaCompatibility", false);
    add("java-settings", "IgnoreJavaWizard", false);
    add("java-settings", "AutomaticJava", true);
    add("java-settings", "AutomaticJavaProvider", QStringLiteral("mojang"));

    // language-settings (LanguagePage)
    add("language-settings", "Language", QString());

    // custom-commands (CustomCommandsPage)
    add("custom-commands", "PreLaunchCommand", QString());
    add("custom-commands", "WrapperCommand", QString());
    add("custom-commands", "PostExitCommand", QString());

    // proxy-settings (ProxyPage)
    add("proxy-settings", "ProxyType", QStringLiteral("None"));
    add("proxy-settings", "ProxyAddr", QStringLiteral("127.0.0.1"));
    add("proxy-settings", "ProxyPort", 8080);
    add("proxy-settings", "ProxyUser", QString());
    add("proxy-settings", "ProxyPass", QString());

    // external-tools (ExternalToolsPage)
    add("external-tools", "JProfilerPath", QVariant());
    add("external-tools", "JVisualVMPath", defaultVisualVmPath());
    add("external-tools", "MCEditPath", QVariant());
    add("external-tools", "JsonEditor", QString());

    // accounts (AccountListPage) : aucun réglage INI propre à la page.

    // apis (APIPage)
    add("apis", "PastebinType", PasteUpload::PasteType::Mclogs);
    add("apis", "PastebinCustomAPIBase", QString());
    add("apis", "MSAClientIDOverride", QString());
    add("apis", "MetaURLOverride", QString());
    add("apis", "FlameKeyOverride", QString());
    add("apis", "UserAgentOverride", QString());
    add("apis", "ModrinthToken", QString());

    // anymc-options (OptionsSyncPage)
    add("anymc-options", "SelectedInstance", QString());

    return entries;
}
}  // namespace

const QList<SettingsCatalog::Entry>& SettingsCatalog::settings()
{
    static const QList<Entry> entries = buildEntries();
    return entries;
}

QStringList SettingsCatalog::pageIds()
{
    return { QStringLiteral("launcher-settings"),
             QStringLiteral("minecraft-settings"),
             QStringLiteral("java-settings"),
             QStringLiteral("language-settings"),
             QStringLiteral("custom-commands"),
             QStringLiteral("proxy-settings"),
             QStringLiteral("external-tools"),
             QStringLiteral("accounts"),
             QStringLiteral("apis"),
             QStringLiteral("anymc-options") };
}

QList<SettingsCatalog::Entry>
SettingsCatalog::settingsForPage(const QString& pageId)
{
    QList<Entry> result;
    for (const Entry& entry : settings())
    {
        if (entry.pageId == pageId)
        {
            result.append(entry);
        }
    }
    return result;
}

void SettingsCatalog::registerInto(SettingsObject& settingsObject)
{
    for (const Entry& entry : settings())
    {
        settingsObject.registerSetting(QStringList(entry.key),
                                       entry.defaultValue);
    }
}
