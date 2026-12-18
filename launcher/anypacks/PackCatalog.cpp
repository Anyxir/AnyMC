/* AnyMC Launcher — lecture et validation du catalogue AnyMC Packs.
 *
 * Le catalogue est recupere a chaque demande (pas de valeur codee en dur) et
 * valide champ par champ. Tout ecart est signale, jamais devine.
 * Deux types de paquets sont acceptes : mods-only (mods seuls) et instance
 * (instance Minecraft complete).
 */
#include "PackCatalog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>

#include "Json.h"

namespace AnyMC
{

QVector<AnyMCPack> parseCatalog(const QByteArray& data, QString& error)
{
    QVector<AnyMCPack> packs;

    QJsonParseError parseError{};
    const auto doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError)
    {
        error = QString("Catalogue AnyMC illisible : %1").arg(parseError.errorString());
        return {};
    }
    if (!doc.isObject())
    {
        error = QString("Catalogue AnyMC : un objet JSON est attendu.");
        return {};
    }

    const auto root = doc.object();
    if (!root.contains("packs") || !root["packs"].isArray())
    {
        error = QString("Catalogue AnyMC : le champ 'packs' est absent ou invalide.");
        return {};
    }

    const auto array = root["packs"].toArray();
    for (const auto& entry : array)
    {
        if (!entry.isObject())
        {
            error = QString("Catalogue AnyMC : une entree n'est pas un objet.");
            return {};
        }
        const auto obj = entry.toObject();

        AnyMCPack pack;
        pack.id = obj["id"].toString();
        pack.name = obj["name"].toString();
        pack.description = obj["description"].toString();
        pack.minecraftVersion = obj["minecraftVersion"].toString();
        pack.loader = obj["loader"].toString();
        pack.loaderVersion = obj["loaderVersion"].toString();  // peut etre absent
        pack.packageType = obj["packageType"].toString();
        // minecraftDir est optionnel : absent = .minecraft, la convention PolyMC.
        if (obj.contains("minecraftDir") && !obj["minecraftDir"].toString().isEmpty())
        {
            pack.minecraftDir = obj["minecraftDir"].toString();
        }
        pack.version = obj["version"].toString();
        pack.fileName = obj["fileName"].toString();
        pack.downloadUrl = obj["downloadUrl"].toString();
        pack.sha256 = obj["sha256"].toString();

        // sizeBytes doit etre present et positif : sans lui, aucune verification
        // de taille n'est possible apres telechargement.
        const auto sizeValue = obj["sizeBytes"];
        if (!sizeValue.isDouble() || sizeValue.toVariant().toLongLong() <= 0)
        {
            error = QString("Catalogue AnyMC : 'sizeBytes' absent ou invalide pour '%1'.").arg(pack.id.isEmpty() ? "?" : pack.id);
            return {};
        }
        pack.sizeBytes = sizeValue.toVariant().toLongLong();

        if (!pack.isValid() || pack.sha256.isEmpty())
        {
            error = QString("Catalogue AnyMC : entree '%1' incomplete ou invalide.").arg(pack.id.isEmpty() ? "?" : pack.id);
            return {};
        }
        if (!isSafeUrl(pack.downloadUrl))
        {
            error = QString("Catalogue AnyMC : URL de telechargement non sure pour '%1'.").arg(pack.id);
            return {};
        }
        if (!isSupportedLoader(pack.loader))
        {
            error = QString("Catalogue AnyMC : loader '%1' non pris en charge pour '%2'.").arg(pack.loader, pack.id);
            return {};
        }
        if (!isSupportedPackageType(pack.packageType))
        {
            error = QString("Catalogue AnyMC : type de paquet '%1' inconnu pour '%2' (attendu : mods-only ou instance).")
                        .arg(pack.packageType, pack.id);
            return {};
        }
        packs.append(pack);
    }

    if (packs.isEmpty())
    {
        error = QString("Catalogue AnyMC : aucun paquet publie.");
        return {};
    }
    return packs;
}

bool isSupportedLoader(const QString& loader)
{
    return loader.compare("fabric", Qt::CaseInsensitive) == 0;
}

bool isSupportedPackageType(const QString& packageType)
{
    return packageType.compare("mods-only", Qt::CaseInsensitive) == 0 || packageType.compare("instance", Qt::CaseInsensitive) == 0;
}

bool isSafeUrl(const QString& url)
{
    const QUrl parsed(url);
    if (!parsed.isValid() || parsed.isRelative())
    {
        return false;
    }
    return parsed.scheme().compare("https", Qt::CaseInsensitive) == 0;
}

}  // namespace AnyMC