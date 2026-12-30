#include "BackupWorlds.h"

#include <QtConcurrentRun>

#include "launch/LaunchTask.h"
#include "minecraft/WorldBackup.h"

BackupWorlds::BackupWorlds(LaunchTask* parent, QString gameRoot)
    : LaunchStep(parent), m_gameRoot(std::move(gameRoot))
{
    connect(&m_watcher, &QFutureWatcherBase::finished, this, [this]() {
        const auto lines = m_watcher.result();
        if (!lines.isEmpty())
        {
            emit logLines(lines, MessageLevel::Launcher);
        }
        // Une sauvegarde ratee est dite dans le journal, elle n'empeche pas
        // de jouer.
        if (*m_cancelled)
        {
            emitFailed(tr("Lancement annulé."));
        }
        else
        {
            emitSucceeded();
        }
    });
}

void BackupWorlds::executeTask()
{
    setStatus(tr("Sauvegarde des mondes..."));
    m_watcher.setFuture(
        QtConcurrent::run([root = m_gameRoot, cancelled = m_cancelled]() {
            return WorldBackup::createMissing(root, *cancelled);
        }));
}

bool BackupWorlds::abort()
{
    *m_cancelled = true;
    return true;
}

#include "moc_BackupWorlds.cpp"
