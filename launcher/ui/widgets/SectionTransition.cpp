#include "SectionTransition.h"

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

SectionTransition::SectionTransition(QWidget* parent) : QStackedWidget(parent)
{
}

void SectionTransition::switchTo(int index)
{
    if (index == currentIndex() || index < 0 || index >= count())
    {
        return;
    }

    auto* previous = currentWidget();
    setCurrentIndex(index);
    auto* next = currentWidget();
    if (!previous || !next || previous == next)
    {
        return;
    }

    auto* effect = new QGraphicsOpacityEffect(next);
    next->setGraphicsEffect(effect);

    auto* animation = new QPropertyAnimation(effect, "opacity", this);
    animation->setDuration(160);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, this, [next]() {
        next->setGraphicsEffect(nullptr);
    });
    animation->start(QPropertyAnimation::DeleteWhenStopped);

    // Le contenu entre par le bas : leger glissement.
    auto* geometryAnimation = new QPropertyAnimation(next, "pos", this);
    geometryAnimation->setDuration(160);
    geometryAnimation->setStartValue(QPoint(next->x(), next->y() + 12));
    geometryAnimation->setEndValue(QPoint(next->x(), next->y()));
    geometryAnimation->setEasingCurve(QEasingCurve::OutCubic);
    geometryAnimation->start(QPropertyAnimation::DeleteWhenStopped);
}