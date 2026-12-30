#include "ProfileInstanceTask.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrlQuery>
#include <QUuid>

#include <memory>

#include "Application.h"
#include "InstanceImportTask.h"
#include "ModrinthAPI.h"
#include "Mrpack.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "net/Download.h"
#include "net/NetJob.h"

namespace
{
const QString kFabric = QStringLiteral("net.fabricmc.fabric-loader");
}

ProfileInstanceTask::ProfileInstanceTask(QStringList projects,
                                         QString gameVersion)
    : m_projects(std::move(projects)),
      m_gameVersion(std::move(gameVersion)),
      m_archive(QDir::temp().filePath(
          "anymc-" + QUuid::createUuid().toString(QUuid::WithoutBraces) +
          ".mrpack"))
{
}

ProfileInstanceTask::~ProfileInstanceTask()
{
    QFile::remove(m_archive);
}

void ProfileInstanceTask::executeTask()
{
    setStatus(tr("Choix des versions des mods..."));
    const auto start = [this]() {
        QHash<QString, QString> wanted;
        for (const auto& project : std::as_const(m_projects))
        {
            wanted.insert(project, QString());
        }
        fetch(wanted);
    };
    auto loaders = APPLICATION->metadataIndex()->get(kFabric);
    auto load = loaders->getLoadTask();
    if (load && load->isRunning())
    {
        connect(load.get(), &Task::finished, this, start);
    }
    else
    {
        start();
    }
}

void ProfileInstanceTask::fetch(const QHash<QString, QString>& wanted)
{
    const QString root = ModrinthAPI().apiRoot();
    auto* job = new NetJob("Profile::Versions", APPLICATION->network());
    QHash<QString, std::shared_ptr<QByteArray>> replies;
    for (auto it = wanted.cbegin(); it != wanted.cend(); ++it)
    {
        m_requested.insert(it.key(), it.value());
        QUrl url(it.value().isEmpty()
                     ? root + "/project/" + it.key() + "/version"
                     : root + "/version/" + it.value());
        if (it.value().isEmpty())
        {
            QUrlQuery query;
            query.addQueryItem("loaders", "[\"fabric\",\"iris\"]");
            query.addQueryItem("game_versions", "[\"" + m_gameVersion + "\"]");
            query.addQueryItem("include_changelog", "false");
            url.setQuery(query);
        }
        auto reply = std::make_shared<QByteArray>();
        job->addNetAction(Net::Download::makeByteArray(url, reply.get()));
        replies.insert(it.key(), reply);
    }
    connect(job, &NetJob::finished, job, &QObject::deleteLater);
    connect(job, &NetJob::failed, this, [this]() {
        emitFailed(tr("Modrinth ne répond pas. Vérifie ta connexion internet, "
                      "puis réessaie."));
    });
    connect(job, &NetJob::succeeded, this, [this, replies]() {
        for (auto it = replies.cbegin(); it != replies.cend(); ++it)
        {
            const auto document = QJsonDocument::fromJson(**it);
            QJsonObject version = document.object();
            for (const auto& value : document.array())
            {
                // La plus recente vient en premier ; une version stable passe
                // avant une beta.
                const auto candidate = value.toObject();
                if (version.isEmpty() ||
                    (version["version_type"] != "release" &&
                     candidate["version_type"] == "release"))
                {
                    version = candidate;
                }
            }
            if (version.isEmpty())
            {
                emitFailed(tr("Un des mods n'existe pas pour Minecraft %1. "
                              "Choisis une autre version. (projet %2)")
                               .arg(m_gameVersion, it.key()));
                return;
            }
            m_versions.insert(it.key(), version);
        }
        QHash<QString, QString> next;
        for (const auto& version : std::as_const(m_versions))
        {
            for (const auto& value : version["dependencies"].toArray())
            {
                const auto dependency = value.toObject();
                const QString project = dependency["project_id"].toString();
                const QString pinned = dependency["version_id"].toString();
                if (dependency["dependency_type"] != "required" ||
                    project.isEmpty())
                {
                    continue;
                }
                // Une version imposee (Iris impose Sodium) l'emporte sur la
                // plus recente, une seule fois.
                if (!m_requested.contains(project) ||
                    (!pinned.isEmpty() && m_requested[project].isEmpty()))
                {
                    next.insert(project, pinned);
                }
            }
        }
        if (next.isEmpty())
        {
            import();
        }
        else
        {
            fetch(next);
        }
    });
    job->start();
}

void ProfileInstanceTask::import()
{
    const auto loader =
        APPLICATION->metadataIndex()->get(kFabric)->getRecommended();
    if (!loader)
    {
        emitFailed(tr("La liste des versions de Fabric est introuvable. "
                      "Vérifie ta connexion internet, puis réessaie."));
        return;
    }
    QJsonArray files;
    QString shader;
    for (const auto& version : std::as_const(m_versions))
    {
        const bool mod = version["loaders"].toArray().contains("fabric");
        files.append(Mrpack::fileEntry(version, mod ? "mods" : "shaderpacks"));
        if (!mod)
        {
            shader = files.last()["path"].toString().section('/', -1);
        }
    }
    // Sans ce reglage, le shader est livre mais eteint.
    QTemporaryDir game;
    QFileInfoList overrides;
    if (!shader.isEmpty())
    {
        QFile settings(game.filePath("config/iris.properties"));
        if (QDir(game.path()).mkpath("config") &&
            settings.open(QIODevice::WriteOnly))
        {
            settings.write("enableShaders=true\nshaderPack=" +
                           shader.toUtf8() + '\n');
            overrides.append(QFileInfo(settings));
        }
    }
    if (!Mrpack::write(m_archive, name(),
                       { { "minecraft", m_gameVersion },
                         { "fabric-loader", loader->descriptor() } },
                       files, game.path(), overrides))
    {
        emitFailed(tr("Le profil n'a pas pu être préparé sur le disque."));
        return;
    }

    auto* task = new InstanceImportTask(QUrl::fromLocalFile(m_archive));
    task->setParent(this);
    task->setParentSettings(m_globalSettings);
    task->setStagingPath(m_stagingPath);
    task->setIcon(m_instIcon);
    task->setGroup(m_instGroup);
    // Sans nom d'origine, l'import ne propose pas de remplacer une instance.
    InstanceName fresh;
    fresh.setName(name());
    task->InstanceName::setName(fresh);
    connect(task, &Task::succeeded, this, &ProfileInstanceTask::emitSucceeded);
    connect(task, &Task::failed, this, &ProfileInstanceTask::emitFailed);
    connect(task, &Task::aborted, this, &ProfileInstanceTask::emitAborted);
    connect(task, &Task::progress, this, &ProfileInstanceTask::setProgress);
    connect(task, &Task::status, this, &ProfileInstanceTask::setStatus);
    connect(task, &Task::details, this, &Task::details);
    task->start();
}

#include "moc_ProfileInstanceTask.cpp"
