#include "RecentPlaces.h"

#include <QDir>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <sstream>

#include <io/stream_reader.h>
#include <tag_compound.h>
#include <tag_list.h>
#include <tag_string.h>
#include <value.h>

#include "FileSystem.h"
#include "GZip.h"
#include "World.h"

std::unique_ptr<nbt::tag_compound> parseServersDat(
    const QString& filename)
{
    try
    {
        QByteArray input = FS::read(filename);
        std::istringstream foo(std::string(input.constData(), input.size()));
        auto pair = nbt::io::read_compound(foo);

        if (pair.first != "")
        {
            return nullptr;
        }

        if (pair.second == nullptr)
        {
            return nullptr;
        }

        return std::move(pair.second);
    }
    catch (...)
    {
        return nullptr;
    }
}

namespace
{
QByteArray readLog(const QFileInfo& info)
{
    // shortcut: journaux de plus de 16 Mo ignores, a lire par blocs si un jeu
    // tres bavard fait perdre ses serveurs
    QFile file(info.absoluteFilePath());
    if (info.size() > 16 * 1024 * 1024 || !file.open(QIODevice::ReadOnly))
    {
        return {};
    }
    const QByteArray data = file.readAll();
    QByteArray plain;
    return info.suffix() != "gz" ? data
           : GZip::unzip(data, plain) ? plain
                                      : QByteArray();
}

/*! Minecraft ne garde pas la date des serveurs : ses journaux, si. */
void findServers(const RecentPlacesSource& source, QList<RecentPlace>& places)
{
    static const QRegularExpression connecting(
        QStringLiteral("Connecting to ([^,\\s]+), (\\d+)"));
    const auto logs =
        QDir(FS::PathCombine(source.gameRoot, "logs"))
            .entryInfoList({ "latest.log", "*.log.gz" }, QDir::Files,
                           QDir::Time);
    QSet<QString> seen;
    for (const auto& log : logs.mid(0, 5))
    {
        auto matches =
            connecting.globalMatch(QString::fromUtf8(readLog(log)));
        QStringList addresses;
        while (matches.hasNext())
        {
            const auto match = matches.next();
            addresses.prepend(match.captured(2) == "25565"
                                  ? match.captured(1)
                                  : match.captured(1) + ':' +
                                        match.captured(2));
        }
        for (const auto& address : addresses)
        {
            if (!seen.contains(address.toLower()))
            {
                seen.insert(address.toLower());
                places.append({ source.instanceId, {}, address, address, {},
                                log.lastModified() });
            }
        }
    }
}

/*! Nom et icone choisis dans la liste de serveurs du jeu. */
void nameServer(const QString& gameRoot, RecentPlace& place)
{
    const auto dat = parseServersDat(FS::PathCombine(gameRoot, "servers.dat"));
    if (!dat || !dat->has_key("servers", nbt::tag_type::List))
    {
        return;
    }
    const auto& servers = dat->at("servers").as<nbt::tag_list>();
    if (servers.el_type() != nbt::tag_type::Compound)
    {
        return;
    }
    const auto text = [](const nbt::tag_compound& tag, const char* key) {
        return tag.has_key(key, nbt::tag_type::String)
                   ? QString::fromStdString(std::string(tag.at(key)))
                   : QString();
    };
    for (const auto& value : servers)
    {
        const auto& server = value.as<nbt::tag_compound>();
        QString address = text(server, "ip").trimmed();
        if (address.endsWith(":25565"))
        {
            address.chop(6);
        }
        if (address.compare(place.server, Qt::CaseInsensitive) == 0)
        {
            const QString name = text(server, "name").trimmed();
            place.name = name.isEmpty() ? place.name : name;
            place.icon = QImage::fromData(
                QByteArray::fromBase64(text(server, "icon").toLatin1()));
            return;
        }
    }
}
}  // namespace

QList<RecentPlace> findRecentPlaces(const QList<RecentPlacesSource>& sources,
                                    int count)
{
    QList<RecentPlace> places;
    QHash<QString, QString> roots;
    for (const auto& source : sources)
    {
        roots.insert(source.instanceId, source.gameRoot);
        findServers(source, places);
        if (!source.worlds)
        {
            continue;
        }
        const QDir saves(FS::PathCombine(source.gameRoot, "saves"));
        for (const auto& folder :
             saves.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        {
            const QFileInfo level(saves.filePath(folder + "/level.dat"));
            if (level.exists())
            {
                places.append({ source.instanceId, folder, {}, folder, {},
                                level.lastModified() });
            }
        }
    }
    std::stable_sort(places.begin(), places.end(),
                     [](const RecentPlace& a, const RecentPlace& b) {
                         return a.played > b.played;
                     });
    places = places.mid(0, count);
    for (auto& place : places)
    {
        const QString root = roots.value(place.instanceId);
        if (place.world.isEmpty())
        {
            nameServer(root, place);
            continue;
        }
        const World world(
            QFileInfo(FS::PathCombine(root, "saves", place.world)));
        place.name = world.name().isEmpty() ? place.name : world.name();
        place.icon = QImage(world.iconFile());
    }
    return places;
}
