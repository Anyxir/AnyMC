/* AnyMC Launcher — installation d'une archive d'instance complete.
 *
 * Distincte de AnyMCPackInstallTask (qui gere les paquets mods-only) : ici
 * l'archive contient une instance Minecraft entiere (instance.cfg,
 * mmc-pack.json, .minecraft/...).
 *
 * L'installation est atomique : tout se passe dans un dossier de staging
 * qui n'est renomme en dossier final qu'une fois l'extraction verifiee.
 * En cas d'echec, le staging est supprime (rollback) et l'appelant garde
 * son instance existante intacte.
 */
#pragma once

#include <QString>
#include <QStringList>

namespace AnyMC
{

class AnyMCPackInstanceInstaller
{
public:
    struct Result
    {
        QString instanceRoot;        // dossier final de l'instance
        QStringList installedFiles;   // fichiers reellement extraits
        QStringList removedEntries;   // entreries supprimees par le nettoyage
    };

    /*! Extrait et installe une archive d'instance dans \p instancesDir.
     *
     *  - l'archive doit contenir un \c instance.cfg (sinon echec)
     *  - les caches, journaux et donnees personnelles du createur sont retires
     *  - \c OverrideJavaLocation est neutralise et \c JavaPath vide : un
     *    chemin Java d'une autre machine ferait echouer le lancement
     *  - le temps de jeu distribue est remis a zero
     *
     *  \return true en cas de succes, false sinon (\p error decrit le probleme,
     *  le staging est toujours supprime en cas d'echec).
     */
    static bool install(const QString& archivePath,
                        const QString& instancesDir,
                        const QString& instanceFolderName,
                        Result& result,
                        QString& error);
};

}  // namespace AnyMC