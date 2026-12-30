#include "WorldBackup.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QRegularExpression>
#include <QStorageInfo>

#include "FileSystem.h"
#include "MMCZip.h"

namespace
{
constexpr int kKeptAutomatic = 3;
constexpr qint64 kFreeSpaceLeft = 5 * 1024LL * 1024 * 1024;

QString text(const char* source)
{
    return QCoreApplication::translate("WorldBackup", source);
}
}  // namespace

QFileInfoList WorldBackup::list(const QString& gameRoot, const QString& world)
{
    // Minecraft ajoute « (1) » quand le nom est deja pris.
    const QRegularExpression name(
        QStringLiteral("^\\d{4}-\\d\\d-\\d\\d_\\d\\d-\\d\\d-\\d\\d_%1"
                       "(_anymc)?( \\(\\d+\\))?\\.zip$")
            .arg(world.isEmpty() ? QStringLiteral(".+")
                                 : QRegularExpression::escape(world)));
    QFileInfoList found =
        QDir(FS::PathCombine(gameRoot, "backups"))
            .entryInfoList({ "*.zip" }, QDir::Files, QDir::Time);
    found.removeIf([&name](const QFileInfo& file) {
        return !name.match(file.fileName()).hasMatch();
    });
    return found;
}

QString WorldBackup::create(const QString& gameRoot, const QString& world,
                            Kind kind, const std::atomic_bool& cancelled)
{
    const QString saves = FS::PathCombine(gameRoot, "saves");
    QFileInfoList files;
    if (world.isEmpty() ||
        !MMCZip::collectFileListRecursively(FS::PathCombine(saves, world),
                                            nullptr, &files))
    {
        return text("ce monde est introuvable");
    }
    // Verrou du jeu, illisible tant que le monde est ouvert.
    files.removeIf([](const QFileInfo& file) {
        return file.fileName() == "session.lock";
    });
    qint64 size = 0;
    for (const auto& file : std::as_const(files))
    {
        size += file.size();
    }
    if (QStorageInfo(gameRoot).bytesAvailable() < size + kFreeSpaceLeft)
    {
        return text("il n'y a pas assez de place sur le disque");
    }

    const QString target = FS::PathCombine(
        gameRoot, "backups",
        QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss_") + world +
            (kind == Kind::Automatic ? "_anymc.zip" : ".zip"));
    // Une sauvegarde coupee en route ne doit pas passer pour une bonne.
    const QString partial = target + ".part";
    if (!FS::ensureFilePathExists(partial))
    {
        return text("le dossier backups ne peut pas être créé");
    }
    QuaZip zip(partial);
    zip.setZip64Enabled(true);
    zip.setUtf8Enabled(true);
    bool ok = zip.open(QuaZip::mdCreate);
    for (const auto& file : std::as_const(files))
    {
        if (!ok || cancelled)
        {
            break;
        }
        ok = MMCZip::compressDirFiles(&zip, saves, { file });
    }
    zip.close();
    if (!ok || cancelled || zip.getZipError() != 0 ||
        !QFile::rename(partial, target))
    {
        QFile::remove(partial);
        return cancelled ? text("sauvegarde annulée")
                         : text("un fichier du monde n'a pas pu être copié");
    }
    return {};
}

QStringList WorldBackup::createMissing(const QString& gameRoot,
                                       const std::atomic_bool& cancelled)
{
    QStringList log;
    const auto worlds = QDir(FS::PathCombine(gameRoot, "saves"))
                            .entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const auto& world : worlds)
    {
        if (cancelled)
        {
            break;
        }
        const QFileInfo level(
            FS::PathCombine(world.absoluteFilePath(), "level.dat"));
        const QString name = world.fileName();
        auto backups = list(gameRoot, name);
        if (!level.exists() ||
            (!backups.isEmpty() &&
             backups.first().lastModified() >= level.lastModified()))
        {
            continue;
        }
        const QString error =
            create(gameRoot, name, Kind::Automatic, cancelled);
        if (!error.isEmpty())
        {
            log << text("Monde « %1 » non sauvegardé : %2.").arg(name, error);
            continue;
        }
        log << text("Monde « %1 » sauvegardé.").arg(name);
        backups = list(gameRoot, name);
        backups.removeIf([](const QFileInfo& file) {
            return !file.fileName().endsWith("_anymc.zip");
        });
        for (int i = kKeptAutomatic; i < backups.size(); ++i)
        {
            QFile::remove(backups.at(i).absoluteFilePath());
        }
    }
    return log;
}
