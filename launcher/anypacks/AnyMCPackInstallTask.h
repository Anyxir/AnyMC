/* AnyMC Launcher — installation d'un paquet du catalogue AnyMC Packs.
 *
 * Le depot ne publie que des archives `mods-only` : elles sont installees dans
 * le dossier de mods d'une instance Fabric compatible. L'instance est creee si
 * besoin, avec le profil du paquet (version Minecraft + loader).
 */
#pragma once

#include <memory>
#include <QString>
#include <QStringList>

#include "anypacks/AnyMCPack.h"
#include "anypacks/PackInstallState.h"
#include "tasks/SequentialTask.h"

class MinecraftInstance;
class PackProfile;

class AnyMCPackInstallTask : public SequentialTask
{
    Q_OBJECT
public:
    explicit AnyMCPackInstallTask(const AnyMCPack& pack, QObject* parent = nullptr);

    /*! Instance creee ou utilisee, valide apres execute(). */
    QString instanceId() const;

    /*! Fichiers reellement installes (les existants ne sont jamais ecrases). */
    QStringList installedFiles() const;

protected:
    void executeTask() override;

private:
    bool prepareInstance();
    bool downloadArchive();
    bool verifyArchive();
    bool installArchive();
    /*! Route vers le bon traitement selon le type du paquet. */
    bool installArchiveTask();
    bool finalizeInstance();
    /*! Applique nom, icône et temps de jeu à une instance importée. */
    bool polishImportedInstance(const QString& instanceRoot, QString& instanceId);
    /*! Met l'ancienne instance d'un paquet à la corbeille (mise à jour). */
    void trashPreviousInstance();

    AnyMCPack m_pack;
    std::shared_ptr<MinecraftInstance> m_instance;
    QString m_archivePath;
    QString m_instanceId;
    QStringList m_installedFiles;
    QStringList m_skippedFiles;
    bool m_downloadSucceeded = false;
    bool m_downloadFailed = false;
    QString m_downloadError;
};