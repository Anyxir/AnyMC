#include "OptionsSyncTask.h"

#include <QDir>
#include <QFileInfo>

#include "Application.h"
#include "FileSystem.h"
#include "anypacks/OptionsSync.h"
#include "minecraft/MinecraftInstance.h"

OptionsSyncTask::OptionsSyncTask(BaseInstance* instance, QObject* parent) : Task(parent), m_instance(instance)
{
    setStatus(tr("Synchronisation des parametres Minecraft"));
}

void OptionsSyncTask::executeTask()
{
    if (!m_instance)
    {
        emitFailed(tr("Aucune instance a synchroniser."));
        return;
    }

    auto mcInstance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!mcInstance)
    {
        // Rien a synchroniser pour une instance non Minecraft.
        emitSucceeded();
        return;
    }

    const QString instanceOptions = FS::PathCombine(mcInstance->gameRoot(), "options.txt");
    if (!QFileInfo::exists(instanceOptions))
    {
        // Le jeu n'a jamais ecrit ses reglages : rien a faire.
        setStatus(tr("Aucun fichier options.txt dans l'instance."));
        emitSucceeded();
        return;
    }

    if (!backupInstanceOptions())
    {
        emitFailed(tr("Sauvegarde des reglages de l'instance impossible."));
        return;
    }

    const bool referenceExists = QFileInfo::exists(m_referenceFile);
    if (!referenceExists || !mergeIntoReference())
    {
        // Pas de reference (ou reference illisible) : on l etablit depuis le jeu.
        if (referenceExists)
        {
            emitFailed(tr("Fusion des reglages impossible."));
            return;
        }
        bool ok = false;
        int version = 0;
        const auto entries = AnyMC::readOptions(instanceOptions, ok, version);
        if (!ok || !AnyMC::writeOptions(m_referenceFile, entries, version))
        {
            emitFailed(tr("Creation du fichier de reference impossible."));
            return;
        }
        setStatus(tr("Fichier de reference cree."));
        emitSucceeded();
        return;
    }

    if (!restoreReferenceIntoInstance())
    {
        emitFailed(tr("Restauration des reglages dans l'instance impossible."));
        return;
    }

    if (!m_conflicts.isEmpty())
    {
        setStatus(tr("Synchronise. %1 parametres en conflit conserves depuis le jeu.").arg(m_conflicts.size()));
    }
    else
    {
        setStatus(tr("Parametres synchronises."));
    }
    emitSucceeded();
}

bool OptionsSyncTask::backupInstanceOptions()
{
    auto mcInstance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!mcInstance)
    {
        return false;
    }
    const QString instanceOptions = FS::PathCombine(mcInstance->gameRoot(), "options.txt");

    FS::ensureFolderPathExists(m_historyDir);
    const QString backup = AnyMC::historyEntryPath(m_historyDir, QDateTime::currentDateTime());

    bool ok = false;
    int version = 0;
    const auto entries = AnyMC::readOptions(instanceOptions, ok, version);
    if (!ok)
    {
        return false;
    }
    if (!AnyMC::writeOptions(backup, entries, version))
    {
        return false;
    }
    setStatus(tr("Sauvegarde horodatee creee."));
    return true;
}

bool OptionsSyncTask::mergeIntoReference()
{
    auto mcInstance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!mcInstance)
    {
        return false;
    }
    const QString instanceOptions = FS::PathCombine(mcInstance->gameRoot(), "options.txt");

    bool instanceOk = false;
    int instanceVersion = 0;
    const auto instanceEntries = AnyMC::readOptions(instanceOptions, instanceOk, instanceVersion);
    if (!instanceOk)
    {
        return false;
    }

    bool referenceOk = false;
    int referenceVersion = 0;
    const auto referenceEntries = AnyMC::readOptions(m_referenceFile, referenceOk, referenceVersion);
    if (!referenceOk)
    {
        return false;
    }

    m_conflicts = AnyMC::conflictingKeys(instanceEntries, referenceEntries);

    // Le schema du jeu en cours est garde : les autres versions ont leur
    // propre fichier, on ne melange pas les versions.
    const int version = instanceVersion != 0 ? instanceVersion : referenceVersion;
    const auto merged = AnyMC::mergeOptions(instanceEntries, referenceEntries);
    if (!AnyMC::writeOptions(m_referenceFile, merged, version))
    {
        return false;
    }
    return true;
}

bool OptionsSyncTask::restoreReferenceIntoInstance()
{
    auto mcInstance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!mcInstance)
    {
        return false;
    }
    const QString instanceOptions = FS::PathCombine(mcInstance->gameRoot(), "options.txt");

    bool referenceOk = false;
    int referenceVersion = 0;
    const auto referenceEntries = AnyMC::readOptions(m_referenceFile, referenceOk, referenceVersion);
    if (!referenceOk)
    {
        return false;
    }

    bool instanceOk = false;
    int instanceVersion = 0;
    const auto instanceEntries = AnyMC::readOptions(instanceOptions, instanceOk, instanceVersion);
    if (!instanceOk)
    {
        return false;
    }

    // Les valeurs du jeu gagnent, les clefs absentes sont ajoutees.
    const int version = instanceVersion != 0 ? instanceVersion : referenceVersion;
    const auto merged = AnyMC::mergeOptions(instanceEntries, referenceEntries);
    return AnyMC::writeOptions(instanceOptions, merged, version);
}

#include "moc_OptionsSyncTask.cpp"