/* AnyMC Launcher — tests du modèle de retour des tâches. */
#include "TaskFeedbackTest.h"

#include <QSignalSpy>
#include <QTest>

#include "tasks/Task.h"
#include "tasks/TaskFeedbackModel.h"

/* Tâche fictive : reste en cours jusqu'à ce qu'on l'arrête. */
class FeedbackRunningTask : public Task
{
    Q_OBJECT

private:
    void executeTask() override
    {
    }
};

/* Tâche fictive : publie statut + progression, puis réussit. */
class FeedbackSuccessTask : public Task
{
    Q_OBJECT

private:
    void executeTask() override
    {
        setStatus(QStringLiteral("Téléchargement"));
        setProgress(50, 100);
        emitSucceeded();
    }
};

/* Tâche fictive : publie statut + progression et reste en cours. */
class FeedbackProgressTask : public Task
{
    Q_OBJECT

private:
    void executeTask() override
    {
        setStatus(QStringLiteral("Téléchargement"));
        setProgress(50, 100);
    }
};

/* Tâche fictive : échoue immédiatement avec une raison. */
class FeedbackFailTask : public Task
{
    Q_OBJECT

private:
    void executeTask() override
    {
        emitFailed(QStringLiteral("réseau coupé"));
    }
};

void TaskFeedbackTest::test_trackAddsRunningEntry()
{
    TaskFeedbackModel model;
    FeedbackSuccessTask task;

    model.track(&task, QStringLiteral("Paquet 1.21.11"));

    QCOMPARE(model.count(), 1);
    const auto entry = model.entryAt(0);
    QCOMPARE(entry.title, QStringLiteral("Paquet 1.21.11"));
    QCOMPARE(static_cast<int>(entry.state),
             static_cast<int>(TaskFeedbackModel::State::Running));
    QVERIFY(entry.task == &task);
    QCOMPARE(entry.done, static_cast<qint64>(-1));
    QCOMPARE(entry.total, static_cast<qint64>(-1));
}

void TaskFeedbackTest::test_progressAndStatusPropagate()
{
    TaskFeedbackModel model;
    FeedbackProgressTask task;
    model.track(&task, QStringLiteral("tâche"));

    task.start();

    QCOMPARE(model.count(), 1);
    const auto entry = model.entryAt(0);
    QCOMPARE(entry.done, static_cast<qint64>(50));
    QCOMPARE(entry.total, static_cast<qint64>(100));
    QCOMPARE(entry.status, QStringLiteral("Téléchargement"));
    QCOMPARE(static_cast<int>(entry.state),
             static_cast<int>(TaskFeedbackModel::State::Running));
}

void TaskFeedbackTest::test_successRemovesEntry()
{
    TaskFeedbackModel model;
    FeedbackSuccessTask task;
    model.track(&task, QStringLiteral("Paquet"));
    QSignalSpy finished(&model, &TaskFeedbackModel::finished);
    QSignalSpy changed(&model, &TaskFeedbackModel::changed);

    task.start();

    QCOMPARE(model.count(), 0);
    QCOMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toString(), QStringLiteral("Paquet"));
    QVERIFY(finished.at(0).at(1).toBool());
    QVERIFY(!changed.isEmpty());
}

void TaskFeedbackTest::test_failureReportsReason()
{
    TaskFeedbackModel model;
    FeedbackFailTask task;
    model.track(&task, QStringLiteral("Paquet"));
    QSignalSpy finished(&model, &TaskFeedbackModel::finished);

    task.start();

    QCOMPARE(model.count(), 0);
    QCOMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toString(), QStringLiteral("Paquet"));
    QVERIFY(!finished.at(0).at(1).toBool());
    QCOMPARE(finished.at(0).at(2).toString(), QStringLiteral("réseau coupé"));
}

void TaskFeedbackTest::test_abortReportsAbort()
{
    TaskFeedbackModel model;
    FeedbackRunningTask task;
    task.setAbortable(true);
    model.track(&task, QStringLiteral("tâche"));
    QSignalSpy finished(&model, &TaskFeedbackModel::finished);

    task.start();
    task.abort();

    QCOMPARE(model.count(), 0);
    QCOMPARE(finished.count(), 1);
    QVERIFY(!finished.at(0).at(1).toBool());
    QCOMPARE(finished.at(0).at(2).toString(), QStringLiteral("Aborted."));
}

void TaskFeedbackTest::test_multipleTasksIndependent()
{
    TaskFeedbackModel model;
    FeedbackSuccessTask first;
    FeedbackFailTask second;
    model.track(&first, QStringLiteral("A"));
    model.track(&second, QStringLiteral("B"));
    QCOMPARE(model.count(), 2);

    first.start();

    QCOMPARE(model.count(), 1);
    QCOMPARE(model.entryAt(0).title, QStringLiteral("B"));

    second.start();

    QCOMPARE(model.count(), 0);
}

void TaskFeedbackTest::test_changedSignalEmitted()
{
    TaskFeedbackModel model;
    QSignalSpy changed(&model, &TaskFeedbackModel::changed);

    FeedbackRunningTask running;
    model.track(&running, QStringLiteral("x"));
    QVERIFY(!changed.isEmpty());

    FeedbackSuccessTask success;
    model.track(&success, QStringLiteral("y"));
    const int before = changed.count();
    success.start();
    QVERIFY(changed.count() > before);
}

QTEST_GUILESS_MAIN(TaskFeedbackTest)

#include "TaskFeedback_test.moc"
