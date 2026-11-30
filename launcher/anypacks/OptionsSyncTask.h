/* AnyMC Launcher — synchronisation de options.txt a la fermeture du jeu.
 *
 * Le point d'accroche est la sortie reelle du processus Minecraft : c'est le
 * seul endroit ou succes et crash sont distingues (LoggedProcess::on_exit).
 * La synchro est volontairement courte : une copie de fichier.
 */
#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>

#include "tasks/Task.h"

class BaseInstance;

class OptionsSyncTask : public Task
{
    Q_OBJECT
public:
    explicit OptionsSyncTask(BaseInstance* instance, QObject* parent = nullptr);

    /*! Fichier de reference (source de verite). */
    void setReferenceFile(const QString& path)
    {
        m_referenceFile = path;
    }

    /*! Dossier des sauvegardes historiquees. */
    void setHistoryDir(const QString& path)
    {
        m_historyDir = path;
    }

    QStringList conflicts() const
    {
        return m_conflicts;
    }

protected:
    void executeTask() override;

private:
    bool backupInstanceOptions();
    bool mergeIntoReference();
    bool restoreReferenceIntoInstance();

    BaseInstance* m_instance = nullptr;
    QString m_referenceFile;
    QString m_historyDir;
    QStringList m_conflicts;
};