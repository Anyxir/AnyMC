/* AnyMC Launcher — donnees d'affichage et taille sur disque des instances. */
#include "InstanceMeta.h"

#include "BaseInstance.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "modplatform/ModAPI.h"

#include <QDateTime>
#include <QDirIterator>
#include <QLocale>

namespace InstanceMeta
{
namespace
{
/*! Profil composants, charge au besoin (hors ligne) : la premiere lecture
 *  de mmc-pack.json est paressee, miroir de
 *  MinecraftInstance::getStatusbarDescription. Appele au chaud une fois par
 *  instance (recomputeInstanceSizes), jamais dans paint(). */
PackProfile* ensureLoaded(BaseInstance* instance)
{
    auto mcInstance = dynamic_cast<MinecraftInstance*>(instance);
    if (!mcInstance)
    {
        return nullptr;
    }
    auto profile = mcInstance->getPackProfile().get();
    if (!profile)
    {
        return nullptr;
    }
    if (profile->getComponentVersion(QStringLiteral("net.minecraft"))
            .isEmpty())
    {
        profile->reload(Net::Mode::Offline);
    }
    return profile;
}
}  // namespace

QStringList loaderNames(BaseInstance* instance)
{
    auto profile = ensureLoaded(instance);
    if (!profile)
    {
        return { QStringLiteral("Vanilla") };
    }
    const auto loaders = profile->getModLoaders();
    if (loaders == ModAPI::Unspecified)
    {
        return { QStringLiteral("Vanilla") };
    }

    QStringList names;
    const ModAPI::ModLoaderType all[] = { ModAPI::Forge,     ModAPI::NeoForge,
                                          ModAPI::Fabric,    ModAPI::Quilt,
                                          ModAPI::LiteLoader, ModAPI::Cauldron };
    for (auto type : all)
    {
        if (loaders.testFlag(type))
        {
            names << ModAPI::getModLoaderString(type);
        }
    }
    if (names.isEmpty())
    {
        return { QStringLiteral("Vanilla") };
    }
    return names;
}

QString loaderLabel(BaseInstance* instance)
{
    return loaderNames(instance).join(QStringLiteral(" + "));
}

QString loaderDisplayName(const QString& label)
{
    QStringList parts = label.split(QStringLiteral(" + "), Qt::SkipEmptyParts);
    for (QString& part : parts)
    {
        const QString key = part.toLower();
        if (key == QLatin1String("neoforge"))
        {
            part = QStringLiteral("NeoForge");
        }
        else if (key == QLatin1String("liteloader"))
        {
            part = QStringLiteral("LiteLoader");
        }
        else
        {
            part = part.left(1).toUpper() + part.mid(1);
        }
    }
    return parts.join(QStringLiteral(" + "));
}

QString versionLabel(BaseInstance* instance)
{
    auto profile = ensureLoaded(instance);
    if (!profile)
    {
        return QString();
    }
    auto mc = profile->getComponent(QStringLiteral("net.minecraft"));
    if (!mc)
    {
        return QString();
    }
    return mc->getVersion().isEmpty() ? mc->getName() : mc->getVersion();
}

/*! Charge les profils de toutes les instances (une passe, hors paint). */
void warmProfiles(const QList<BaseInstance*>& instances)
{
    for (BaseInstance* instance : instances)
    {
        ensureLoaded(instance);
    }
}

qint64 directorySize(const QString& root)
{
    if (root.isEmpty())
    {
        return 0;
    }
    qint64 total = 0;
    // Files|Hidden|System : ni "." ni "..", mais bien les fichiers caches.
    QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

QString lastLaunchStamp(BaseInstance* instance)
{
    if (!instance || instance->lastLaunch() <= 0)
    {
        return QString();
    }
    return QLocale::system().toString(
        QDateTime::fromMSecsSinceEpoch(instance->lastLaunch()),
        QLocale::ShortFormat);
}
}  // namespace InstanceMeta
