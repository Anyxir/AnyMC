#include "Mrpack.h"

#include <QDir>
#include <QJsonDocument>

#include <quazip/JlCompress.h>
#include <quazip/quazipfile.h>

QJsonObject Mrpack::fileEntry(const QJsonObject& version,
                              const QString& folder, const QString& sha1,
                              bool optional)
{
    const auto files = version["files"].toArray();
    QJsonObject chosen;
    for (const auto& value : files)
    {
        const auto file = value.toObject();
        if (sha1.isEmpty() ? file["primary"].toBool() || chosen.isEmpty()
                           : file["hashes"].toObject()["sha1"] == sha1)
        {
            chosen = file;
        }
    }
    if (chosen.isEmpty())
    {
        return {};
    }
    return { { "path", folder + '/' + chosen["filename"].toString() },
             { "hashes", chosen["hashes"] },
             { "env", QJsonObject{ { "client",
                                     optional ? "optional" : "required" },
                                   { "server", "optional" } } },
             { "downloads", QJsonArray{ chosen["url"] } },
             { "fileSize", chosen["size"] } };
}

bool Mrpack::write(const QString& target, const QString& name,
                   const QJsonObject& dependencies, const QJsonArray& files,
                   const QString& root, const QFileInfoList& overrides)
{
    const QByteArray index =
        QJsonDocument(QJsonObject{ { "formatVersion", 1 },
                                   { "game", "minecraft" },
                                   { "versionId", "1.0.0" },
                                   { "name", name },
                                   { "files", files },
                                   { "dependencies", dependencies } })
            .toJson();
    QuaZip zip(target);
    zip.setUtf8Enabled(true);
    bool ok = zip.open(QuaZip::mdCreate);
    if (ok)
    {
        QuaZipFile file(&zip);
        ok = file.open(QIODevice::WriteOnly,
                       QuaZipNewInfo("modrinth.index.json")) &&
             file.write(index) == index.size();
        file.close();
    }
    const QDir directory(root);
    for (const auto& file : overrides)
    {
        ok = ok && JlCompress::compressFile(
                       &zip, file.absoluteFilePath(),
                       "overrides/" +
                           directory.relativeFilePath(file.absoluteFilePath()));
    }
    zip.close();
    if (!ok || zip.getZipError() != 0)
    {
        QFile::remove(target);
        return false;
    }
    return true;
}
