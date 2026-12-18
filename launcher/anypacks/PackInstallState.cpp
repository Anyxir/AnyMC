#include "PackInstallState.h"

#include <QJsonDocument>
#include <QJsonObject>

#include "settings/SettingsObject.h"

namespace AnyMC
{

namespace
{
const QString kStorageKey = QStringLiteral("AnyMCPackInstalls");
}  // namespace

PackInstallState::PackInstallState(std::shared_ptr<SettingsObject> settings) : m_settings(std::move(settings))
{
    // La cle doit etre enregistree avant tout set() : sans cela l ecriture
    // echoue silencieusement. L enregistrement est idempotent (contains).
    if (m_settings && !m_settings->contains(kStorageKey))
    {
        m_settings->registerSetting(kStorageKey, QString());
    }
}

QVariantMap PackInstallState::load() const
{
    if (!m_settings)
    {
        return {};
    }
    const QString raw = m_settings->get(kStorageKey).toString();
    if (raw.isEmpty())
    {
        return {};
    }
    QJsonParseError parseError{};
    const auto doc = QJsonDocument::fromJson(raw.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        // Cle corrompue : on repart d un etat vide plutot que de planter.
        qWarning() << "AnyMC: suivi des installations illisible, reinitialise.";
        return {};
    }
    return doc.object().toVariantMap();
}

void PackInstallState::save(const QVariantMap& map)
{
    if (!m_settings)
    {
        return;
    }
    const QJsonObject obj = QJsonObject::fromVariantMap(map);
    m_settings->set(kStorageKey, QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact)));
}

QString PackInstallState::installedVersion(const QString& packId) const
{
    return load().value(packId).toMap().value("version").toString();
}

QString PackInstallState::instanceId(const QString& packId) const
{
    return load().value(packId).toMap().value("instanceId").toString();
}

void PackInstallState::record(const QString& packId, const QString& version, const QString& instanceId)
{
    if (packId.isEmpty())
    {
        return;
    }
    auto map = load();
    QVariantMap entry;
    entry["version"] = version;
    entry["instanceId"] = instanceId;
    map[packId] = entry;
    save(map);
}

void PackInstallState::forget(const QString& packId)
{
    auto map = load();
    if (map.remove(packId) > 0)
    {
        save(map);
    }
}

PackInstallState::Status PackInstallState::statusFor(const QString& packId, const QString& catalogVersion) const
{
    const QString installed = installedVersion(packId);
    if (installed.isEmpty())
    {
        return Status::NotInstalled;
    }
    if (installed == catalogVersion)
    {
        return Status::Installed;
    }
    return Status::UpdateAvailable;
}

}  // namespace AnyMC