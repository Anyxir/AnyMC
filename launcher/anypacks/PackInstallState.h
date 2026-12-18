/* AnyMC Launcher — suivi local des installations de paquets.
 *
 * Le catalogue ne connait pas l'etat de la machine : c'est ce suivi qui
 * permet d'afficher Installer / Installe / Mettre a jour, et de retrouver
 * l'instance creee par un paquet lors d'une mise a jour.
 *
 * Le stockage est une chaine JSON dans une seule cle des reglages du
 * launcher (AnyMC.cfg) : robuste, lisible, et aucun conflit avec les
 * reglages existants.
 */
#pragma once

#include <QString>
#include <memory>
#include <QVariantMap>

class SettingsObject;

namespace AnyMC
{

class PackInstallState
{
public:
    enum class Status
    {
        NotInstalled,     // aucun paquet de cet id installe
        Installed,        // la version du catalogue est installee
        UpdateAvailable   // une version differente est installee
    };

    explicit PackInstallState(std::shared_ptr<SettingsObject> settings);

    /*! Version installee, chaine vide si jamais installe. */
    QString installedVersion(const QString& packId) const;
    /*! Identifiant de l'instance creee, chaine vide si inconnue. */
    QString instanceId(const QString& packId) const;

    void record(const QString& packId, const QString& version, const QString& instanceId);

    /*! Oublie un paquet (instance supprimee par l utilisateur). */
    void forget(const QString& packId);

    Status statusFor(const QString& packId, const QString& catalogVersion) const;

private:
    QVariantMap load() const;
    void save(const QVariantMap& map);

    std::shared_ptr<SettingsObject> m_settings;
};

}  // namespace AnyMC