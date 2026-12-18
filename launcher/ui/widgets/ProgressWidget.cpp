// Licensed under the Apache-2.0 license. See README.md for details.

#include "ProgressWidget.h"
#include <QEventLoop>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "../themes/AnyMCStyle.h"
#include "tasks/Task.h"

namespace
{
// Interpolation largeur (spec 6) : 180 ms outCubic.
constexpr int kProgressMs = 180;
}  // namespace

ProgressWidget::ProgressWidget(QWidget* parent, bool show_label)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    if (show_label)
    {
        m_label = new QLabel(this);
        m_label->setWordWrap(true);
        layout->addWidget(m_label);
    }

    m_bar = new QProgressBar(this);
    m_bar->setMinimum(0);
    m_bar->setMaximum(100);
    layout->addWidget(m_bar);

    setLayout(layout);
}

void ProgressWidget::reset()
{
    m_bar->reset();
}

void ProgressWidget::progressFormat(QString format)
{
    if (format.isEmpty())
    {
        m_bar->setTextVisible(false);
    }
    else
    {
        m_bar->setFormat(format);
    }
}

void ProgressWidget::watch(Task* task)
{
    if (!task)
    {
        return;
    }

    if (m_task)
    {
        disconnect(m_task, nullptr, this, nullptr);
    }

    m_task = task;

    connect(m_task, &Task::finished, this, &ProgressWidget::handleTaskFinish);
    connect(m_task, &Task::status, this, &ProgressWidget::handleTaskStatus);
    connect(m_task, &Task::progress, this, &ProgressWidget::handleTaskProgress);
    connect(m_task, &Task::destroyed, this, &ProgressWidget::taskDestroyed);

    show();
}

void ProgressWidget::start(Task* task)
{
    watch(task);
    if (!m_task->isRunning())
    {
        QMetaObject::invokeMethod(m_task, "start", Qt::QueuedConnection);
    }
}

bool ProgressWidget::exec(std::shared_ptr<Task> task)
{
    QEventLoop loop;

    connect(task.get(), &Task::finished, &loop, &QEventLoop::quit);

    start(task.get());

    if (task->isRunning())
    {
        loop.exec();
    }

    return task->wasSuccessful();
}

void ProgressWidget::show()
{
    setHidden(false);
}
void ProgressWidget::hide()
{
    setHidden(true);
}

void ProgressWidget::handleTaskFinish()
{
    if (!m_task->wasSuccessful() && m_label)
    {
        m_label->setText(m_task->failReason());
    }

    if (m_hide_if_inactive)
    {
        hide();
    }
}
void ProgressWidget::handleTaskStatus(const QString& status)
{
    if (m_label)
    {
        m_label->setText(status);
    }
}
void ProgressWidget::handleTaskProgress(qint64 current, qint64 total)
{
    m_bar->setMaximum(total);
    const int target = static_cast<int>(current);
    // Reduced-motion (spec 2.7) : saut direct, aucune interpolation.
    if (!AnyMCStyle::animationsEnabled())
    {
        m_bar->setValue(target);
        return;
    }
    // La barre rejoint la cible en 180 ms ; une seule animation a la fois
    // (les evenements de progress frequent se relancent, travaille GUI
    // thread leger, jamais de thread ni de boucle bloquante).
    if (!m_valueAnim)
    {
        m_valueAnim = new QVariantAnimation(this);
        m_valueAnim->setDuration(kProgressMs);
        m_valueAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_valueAnim, &QVariantAnimation::valueChanged, this,
                [this](const QVariant& value) { m_bar->setValue(value.toInt()); });
    }
    if (m_valueAnim->state() == QAbstractAnimation::Running)
    {
        m_valueAnim->stop();
    }
    m_valueAnim->setStartValue(m_bar->value());
    m_valueAnim->setEndValue(target);
    m_valueAnim->start();
}
void ProgressWidget::taskDestroyed()
{
    m_task = nullptr;
}

#include "moc_ProgressWidget.cpp"
