#include "AnimatedPage.h"

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QShowEvent>

AnimatedPage::AnimatedPage(QWidget* parent) : QWidget(parent)
{
    m_effect = new QGraphicsOpacityEffect(this);
    m_effect->setOpacity(1.0);
    setGraphicsEffect(m_effect);
}

void AnimatedPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    if (m_animated)
    {
        return;
    }
    m_animated = true;

    // Fondu d'entree.
    m_fade = new QPropertyAnimation(m_effect, "opacity", this);
    m_fade->setDuration(180);
    m_fade->setStartValue(0.0);
    m_fade->setEndValue(1.0);
    m_fade->setEasingCurve(QEasingCurve::OutCubic);

    // Legere montee, pour donner du relief sans faire bouger la mise en page.
    m_slide = new QPropertyAnimation(this, "pos", this);
    m_slide->setDuration(180);
    const QPoint start(x(), y() + 8);
    m_slide->setStartValue(start);
    m_slide->setEndValue(QPoint(x(), y()));
    m_slide->setEasingCurve(QEasingCurve::OutCubic);

    m_fade->start(QPropertyAnimation::DeleteWhenStopped);
    m_slide->start(QPropertyAnimation::DeleteWhenStopped);
    m_fade = nullptr;
    m_slide = nullptr;
}