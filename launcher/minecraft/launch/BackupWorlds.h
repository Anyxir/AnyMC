/* AnyMC Launcher — sauvegarde les mondes modifies avant de lancer le jeu. */
#pragma once

#include <QFutureWatcher>
#include <QStringList>

#include <atomic>
#include <memory>

#include "launch/LaunchStep.h"

class BackupWorlds : public LaunchStep
{
    Q_OBJECT
public:
    BackupWorlds(LaunchTask* parent, QString gameRoot);

    void executeTask() override;
    bool abort() override;
    bool canAbort() const override
    {
        return true;
    }

private:
    QString m_gameRoot;
    // Partage : le fil de sauvegarde peut finir apres nous.
    std::shared_ptr<std::atomic_bool> m_cancelled =
        std::make_shared<std::atomic_bool>(false);
    QFutureWatcher<QStringList> m_watcher;
};
