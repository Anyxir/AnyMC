#include "SkinsRestorer.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPainter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrl>
#include <QUuid>

#include "FileSystem.h"

namespace
{
QJsonObject readObject(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly)
               ? QJsonDocument::fromJson(file.readAll()).object()
               : QJsonObject();
}

bool writeObject(const QString& path, const QJsonObject& object)
{
    if (!FS::ensureFilePathExists(path))
    {
        return false;
    }
    QSaveFile file(path);
    const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return file.open(QIODevice::WriteOnly) &&
           file.write(data) == data.size() && file.commit();
}

QString playerFile(const QString& folder, const QString& uuid)
{
    // Les comptes gardent l'uuid sans tirets, le mod l'ecrit avec.
    const QUuid id =
        QUuid::fromRfc4122(QByteArray::fromHex(uuid.toLatin1()));
    return id.isNull() ? QString()
                       : FS::PathCombine(folder, "players",
                                         id.toString(QUuid::WithoutBraces) +
                                             ".player");
}

QJsonObject textures(const QJsonObject& data)
{
    return QJsonDocument::fromJson(
               QByteArray::fromBase64(data["value"].toString().toLatin1()))
        .object()["textures"]
        .toObject()["SKIN"]
        .toObject();
}
}  // namespace

QString SkinsRestorer::Skin::label() const
{
    if (type == "PLAYER")
    {
        return data["lastKnownName"].toString(identifier);
    }
    QString name = identifier;
    static const QRegularExpression prefix("^(sr-recommendation-|anymc-)");
    name.remove(prefix).replace('-', ' ');
    return name.left(1).toUpper() + name.mid(1);
}

QString SkinsRestorer::Skin::textureUrl() const
{
    QUrl url(textures(data)["url"].toString());
    url.setScheme("https");
    return url.host() == "textures.minecraft.net" ? url.toString() : QString();
}

bool SkinsRestorer::Skin::isSlim() const
{
    return textures(data)["metadata"].toObject()["model"].toString() == "slim";
}

QString SkinsRestorer::identifierFor(const QString& name)
{
    static const QRegularExpression unsafe("[^a-z0-9_]+");
    static const QRegularExpression edges("^-+|-+$");
    QString clean = name.toLower().replace(unsafe, "-").left(40);
    clean.remove(edges);
    return "anymc-" + (clean.isEmpty() ? QStringLiteral("skin") : clean);
}

SkinsRestorer::Skin SkinsRestorer::customSkin(const QString& identifier,
                                              const QString& value,
                                              const QString& signature)
{
    return { "CUSTOM",
             identifier,
             { { "skinName", identifier },
               { "value", value },
               { "signature", signature },
               { "dataVersion", 1 } } };
}

QString SkinsRestorer::folderIn(const QString& gameRoot)
{
    return FS::PathCombine(gameRoot, "config", "skinsrestorer");
}

bool SkinsRestorer::isInstalled(const QString& modsRoot)
{
    return !QDir(modsRoot)
                .entryList({ "*skinsrestorer*.jar" }, QDir::Files)
                .isEmpty();
}

QList<SkinsRestorer::Skin> SkinsRestorer::readSkins(const QString& folder)
{
    QList<Skin> skins;
    const QDir dir(FS::PathCombine(folder, "skins"));
    const auto files = dir.entryInfoList({ "*.customskin", "*.playerskin" },
                                         QDir::Files, QDir::Time);
    for (const auto& file : files)
    {
        const Skin skin{ file.suffix() == "playerskin" ? "PLAYER" : "CUSTOM",
                         file.completeBaseName(),
                         readObject(file.absoluteFilePath()) };
        if (!skin.textureUrl().isEmpty())
        {
            skins.append(skin);
        }
    }
    return skins;
}

SkinsRestorer::Skin SkinsRestorer::currentSkin(const QString& folder,
                                               const QString& uuid)
{
    const auto choice =
        readObject(playerFile(folder, uuid))["skinIdentifier"].toObject();
    return { choice["type"].toString(), choice["identifier"].toString(), {} };
}

bool SkinsRestorer::saveSkin(const QString& folder, const Skin& skin)
{
    return skin.isValid() &&
           writeObject(FS::PathCombine(folder, "skins",
                                       skin.identifier +
                                           (skin.type == "PLAYER"
                                                ? ".playerskin"
                                                : ".customskin")),
                       skin.data);
}

bool SkinsRestorer::applySkin(const QString& folder, const QString& uuid,
                              const Skin& skin)
{
    const QString path = playerFile(folder, uuid);
    if (path.isEmpty() || !saveSkin(folder, skin))
    {
        return false;
    }
    QJsonObject player = readObject(path);
    // Un fichier illisible n'est pas ecrase : il peut contenir des favoris.
    if (player.isEmpty() && QFile::exists(path))
    {
        return false;
    }
    if (player.isEmpty())
    {
        player = { { "uniqueId", QFileInfo(path).completeBaseName() },
                   { "favourites", QJsonArray() },
                   { "dataVersion", 1 } };
    }
    const QJsonObject choice{ { "identifier", skin.identifier },
                              { "type", skin.type } };
    QJsonArray history = player["history"].toArray();
    history.append(
        QJsonObject{ { "timestamp", QDateTime::currentSecsSinceEpoch() },
                     { "skinIdentifier", choice } });
    player["history"] = history;
    player["skinIdentifier"] = choice;
    return writeObject(path, player);
}

QImage SkinsRestorer::renderFront(const QImage& texture, bool slim)
{
    if (texture.width() != 64 ||
        (texture.height() != 64 && texture.height() != 32))
    {
        return {};
    }
    const bool legacy = texture.height() == 32;
    const int arm = slim ? 3 : 4;
    QImage front(16, 32, QImage::Format_ARGB32_Premultiplied);
    front.fill(Qt::transparent);
    QPainter painter(&front);
    const auto part = [&](int x, int y, int u, int v, int width, int height) {
        painter.drawImage(x, y, texture, u, v, width, height);
    };
    part(4, 0, 8, 8, 8, 8);
    part(4, 8, 20, 20, 8, 12);
    part(4 - arm, 8, 44, 20, arm, 12);
    part(4, 20, 4, 20, 4, 12);
    if (legacy)
    {
        // Anciens skins : le cote gauche est le miroir du droit.
        const QImage flipped = texture.flipped(Qt::Horizontal);
        painter.drawImage(12, 8, flipped, 64 - 44 - arm, 20, arm, 12);
        painter.drawImage(8, 20, flipped, 64 - 4 - 4, 20, 4, 12);
    }
    else
    {
        part(12, 8, 36, 52, arm, 12);
        part(8, 20, 20, 52, 4, 12);
        // Seconde couche : veste, manches, pantalon.
        part(4, 8, 20, 36, 8, 12);
        part(4 - arm, 8, 44, 36, arm, 12);
        part(12, 8, 52, 52, arm, 12);
        part(4, 20, 4, 36, 4, 12);
        part(8, 20, 4, 52, 4, 12);
    }
    part(4, 0, 40, 8, 8, 8);
    return front;
}
