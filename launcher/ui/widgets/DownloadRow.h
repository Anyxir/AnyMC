/* AnyMC Launcher — une ligne de telechargement en cours ou termine.
 *
 * Reutilise ProgressWidget (widget deja present dans le projet) plutot que de
 * redessiner une barre de progression.
 */
#pragma once

#include <QWidget>

#include "QObjectPtr.h"

class Task;
class QLabel;

class DownloadRow : public QWidget
{
    Q_OBJECT
public:
    explicit DownloadRow(Task* task, QWidget* parent = nullptr);

private:
    shared_qobject_ptr<Task> m_task;
    QLabel* m_status = nullptr;
};