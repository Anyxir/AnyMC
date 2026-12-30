/* AnyMC Launcher — modèle de suivi des tâches pour l'interface. */
#include "TaskFeedbackModel.h"

#include "Task.h"

TaskFeedbackModel::TaskFeedbackModel(QObject* parent)
    : QObject(parent)
{
}

void TaskFeedbackModel::track(Task* task, const QString& title)
{
    if (!task)
    {
        return;
    }

    Entry entry;
    entry.task = task;
    entry.title = title;
    m_entries.append(entry);
    emit changed();

    connect(task, &Task::progress, this, [this, task](qint64 done, qint64 total) {
        const int row = rowOf(task);
        if (row < 0)
        {
            return;
        }
        m_entries[row].done = done;
        m_entries[row].total = total;
        emit changed();
    });
    connect(task, &Task::status, this,
            [this, task](const QString& status) {
                const int row = rowOf(task);
                if (row < 0)
                {
                    return;
                }
                m_entries[row].status = status;
                emit changed();
            });
    connect(task, &Task::succeeded, this, [this, task]() {
        finish(task, true, QString());
    });
    connect(task, &Task::failed, this, [this, task](const QString& reason) {
        finish(task, false, reason);
    });
    connect(task, &Task::aborted, this, [this, task]() {
        finish(task, false, task->failReason());
    });
}

int TaskFeedbackModel::count() const
{
    return m_entries.size();
}

TaskFeedbackModel::Entry TaskFeedbackModel::entryAt(int index) const
{
    return m_entries.value(index);
}

int TaskFeedbackModel::rowOf(Task* task) const
{
    for (int row = 0; row < m_entries.size(); ++row)
    {
        if (m_entries[row].task == task)
        {
            return row;
        }
    }
    return -1;
}

void TaskFeedbackModel::finish(Task* task, bool success, const QString& reason)
{
    const int row = rowOf(task);
    if (row < 0)
    {
        return;
    }
    m_entries[row].state = success ? State::Succeeded : State::Failed;
    m_entries[row].failReason = reason;
    emit finished(m_entries[row].title, success, reason);
    m_entries.removeAt(row);
    emit changed();
}

#include "moc_TaskFeedbackModel.cpp"
