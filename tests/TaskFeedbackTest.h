/* AnyMC Launcher — tests du modèle de retour des tâches. */
#pragma once

#include <QObject>

class TaskFeedbackTest : public QObject
{
    Q_OBJECT

private slots:
    void test_trackAddsRunningEntry();
    void test_progressAndStatusPropagate();
    void test_successRemovesEntry();
    void test_failureReportsReason();
    void test_abortReportsAbort();
    void test_multipleTasksIndependent();
    void test_changedSignalEmitted();
};
