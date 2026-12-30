/* AnyMC Launcher — modèle de suivi des tâches pour l'interface. */
#pragma once

#include <QList>
#include <QObject>
#include <QString>

class Task;

/*!
 * Suit les tâches en cours pour l'indicateur de tâches et les toasts.
 * QObject seul : aucune dépendance QtWidgets, la vue s'y branche.
 *
 * Contrat : track() doit être appelé tant que la tâche tourne (avant la
 * fin). Une tâche détruite sans signal terminal reste en liste — le
 * pilotage (Jalon 2) suit des tâches qui vivent au moins leur durée.
 */
class TaskFeedbackModel : public QObject
{
    Q_OBJECT
public:
    enum class State
    {
        Running,
        Succeeded,
        Failed
    };
    Q_ENUM(State)

    struct Entry
    {
        Task* task = nullptr;
        QString title;
        State state = State::Running;
        qint64 done = -1;
        qint64 total = -1;
        QString status;
        QString failReason;
    };

    explicit TaskFeedbackModel(QObject* parent = nullptr);

    /*! Commence le suivi d'une tâche sous un titre affichable. */
    void track(Task* task, const QString& title);

    int count() const;
    Entry entryAt(int index) const;

signals:
    /*! Émise à chaque mutation (ajout, progression, retrait). */
    void changed();
    /*! Émise avant le retrait d'une tâche terminée. */
    void finished(QString title, bool success, QString reason);

private:
    int rowOf(Task* task) const;
    void finish(Task* task, bool success, const QString& reason);

    QList<Entry> m_entries;
};
