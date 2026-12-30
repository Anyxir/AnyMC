#include "ModrinthFiles.h"

#include "ModrinthAPI.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QtConcurrentRun>

#include <memory>

namespace
{
QHash<QString, QString> hashFiles(const QStringList& files)
{
    QHash<QString, QString> hashes;
    for (const auto& path : files)
    {
        QFile file(path);
        QCryptographicHash hash(QCryptographicHash::Sha1);
        if (file.open(QIODevice::ReadOnly) && hash.addData(&file))
        {
            hashes.insert(path, QString::fromLatin1(hash.result().toHex()));
        }
    }
    return hashes;
}

/*! Change des que le contenu du fichier a pu changer. */
QString cacheKey(const QString& path)
{
    const QFileInfo info(path);
    return QStringLiteral("%1|%2|%3")
        .arg(path)
        .arg(info.size())
        .arg(info.lastModified().toMSecsSinceEpoch());
}

/*! Lance un travail qui se garde en vie, avec son tampon, jusqu'a sa fin :
 *  l'appelant peut disparaitre avant la reponse. */
void runAlone(const NetJob::Ptr& job,
              const std::shared_ptr<QByteArray>& response)
{
    auto keep = std::make_shared<NetJob::Ptr>(job);
    QObject::connect(job.get(), &NetJob::finished, job.get(),
                     [keep, response]() { keep->reset(); });
    job->start();
}

QHash<QString, ModrinthFiles::Project>& projectCache()
{
    static QHash<QString, ModrinthFiles::Project> cache;
    return cache;
}
}  // namespace

void ModrinthFiles::lookup(
    const QStringList& files, QObject* context,
    std::function<void(bool, const Matches&)> done)
{
    auto* watcher = new QFutureWatcher<QHash<QString, QString>>(context);
    QObject::connect(watcher, &QFutureWatcherBase::finished, context, [=]() {
        const auto hashes = watcher->result();
        watcher->deleteLater();
        Matches matches;
        for (auto it = hashes.cbegin(); it != hashes.cend(); ++it)
        {
            matches.insert(it.key(), { it.value(), {} });
        }
        if (matches.isEmpty())
        {
            done(true, matches);
            return;
        }
        auto response = std::make_shared<QByteArray>();
        auto job = ModrinthAPI().currentVersions(hashes.values(), "sha1",
                                                 response.get());
        auto* raw = job.get();
        QObject::connect(raw, &NetJob::succeeded, context, [=]() mutable {
            const auto versions =
                QJsonDocument::fromJson(*response).object();
            for (auto& match : matches)
            {
                match.version = versions.value(match.sha1).toObject();
            }
            done(true, matches);
        });
        QObject::connect(raw, &NetJob::failed, context,
                         [=]() { done(false, matches); });
        runAlone(job, response);
    });
    watcher->setFuture(QtConcurrent::run(hashFiles, files));
}

void ModrinthFiles::identify(const QStringList& files, QObject* context,
                             std::function<void(const Projects&)> done)
{
    Projects known;
    QStringList unknown;
    for (const auto& path : files)
    {
        const auto cached = projectCache().constFind(cacheKey(path));
        if (cached == projectCache().constEnd())
        {
            unknown.append(path);
        }
        else if (!cached->id.isEmpty())
        {
            known.insert(path, *cached);
        }
    }
    if (unknown.isEmpty())
    {
        done(known);
        return;
    }
    lookup(unknown, context, [=](bool ok, const Matches& matches) {
        QSet<QString> ids;
        for (const auto& match : matches)
        {
            ids.insert(match.version.value("project_id").toString());
        }
        ids.remove(QString());
        if (!ok || ids.isEmpty())
        {
            for (const auto& path : ok ? unknown : QStringList())
            {
                projectCache().insert(cacheKey(path), {});
            }
            done(known);
            return;
        }
        auto response = std::make_shared<QByteArray>();
        auto job = ModrinthAPI().getProjects(ids.values(), response.get());
        auto* raw = job.get();
        QObject::connect(raw, &NetJob::succeeded, context, [=]() {
            QHash<QString, Project> byId;
            for (const auto& value :
                 QJsonDocument::fromJson(*response).array())
            {
                const auto object = value.toObject();
                const QString id = object.value("id").toString();
                byId.insert(id, { id, object.value("title").toString(),
                                  object.value("description").toString(),
                                  object.value("icon_url").toString() });
            }
            Projects result = known;
            for (auto it = matches.cbegin(); it != matches.cend(); ++it)
            {
                const auto project = byId.value(
                    it->version.value("project_id").toString());
                projectCache().insert(cacheKey(it.key()), project);
                if (!project.id.isEmpty())
                {
                    result.insert(it.key(), project);
                }
            }
            done(result);
        });
        QObject::connect(raw, &NetJob::failed, context,
                         [=]() { done(known); });
        runAlone(job, response);
    });
}
