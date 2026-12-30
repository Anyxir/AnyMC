#include "DownloadRow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "tasks/Task.h"
#include "ui/widgets/ProgressWidget.h"

DownloadRow::DownloadRow(Task* task, QWidget* parent) : QWidget(parent), m_task(task)
{
    setObjectName(QStringLiteral("downloadRow"));
    setAttribute(Qt::WA_StyledBackground, true);
    // Le style vit dans anymc_controls.qss (feuille globale) depuis le
    // Jalon 2 : plus de feuille propre par ligne.

    auto root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 10);
    root->setSpacing(4);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("downloadStatus"));
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    auto progress = new ProgressWidget(this);
    progress->watch(task);
    progress->hideIfInactive(true);
    root->addWidget(progress);

    if (task->isRunning())
    {
        m_status->setText(task->getStatus());
    }
    else
    {
        m_status->setText(tr("Termine."));
    }
}