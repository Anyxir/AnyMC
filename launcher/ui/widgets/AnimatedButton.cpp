#include "AnimatedButton.h"

#include <QEnterEvent>
#include <QEvent>
#include <QPainter>
#include <QPropertyAnimation>

AnimatedButton::AnimatedButton(QWidget* parent) : QPushButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(28);
}

AnimatedButton::AnimatedButton(const QString& text, QWidget* parent) : AnimatedButton(parent)
{
    setText(text);
}

void AnimatedButton::setHoverAlpha(qreal value)
{
    m_hoverAlpha = value;
    update();
}

void AnimatedButton::enterEvent(QEnterEvent* event)
{
    QPushButton::enterEvent(event);
    startHover(true);
}

void AnimatedButton::leaveEvent(QEvent* event)
{
    QPushButton::leaveEvent(event);
    startHover(false);
}

void AnimatedButton::startHover(bool hovered)
{
    if (isEnabled() == false)
    {
        return;
    }
    auto* animation = new QPropertyAnimation(this, "hoverAlpha", this);
    animation->setDuration(140);
    animation->setStartValue(m_hoverAlpha);
    animation->setEndValue(hovered ? 1.0 : 0.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    animation->start(QPropertyAnimation::DeleteWhenStopped);
}

void AnimatedButton::paintEvent(QPaintEvent* event)
{
    // Fond dessine par Qt (QSS), puis un simple liseré clair au survol.
    // On ne peint jamais de rectangle plein : cela effacerait la couleur
    // definie dans le design system.
    QPushButton::paintEvent(event);

    if (m_hoverAlpha <= 0.01 || !isEnabled())
    {
        return;
    }

    QPainter painterLocal(this);
    painterLocal.setRenderHint(QPainter::Antialiasing, true);

    QColor glow(27, 217, 106, int(m_hoverAlpha * 120));
    painterLocal.setPen(QPen(glow, 1.2));
    painterLocal.setBrush(Qt::NoBrush);
    painterLocal.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 5, 5);

    QColor tint(255, 255, 255, int(m_hoverAlpha * 10));
    painterLocal.setBrush(tint);
    painterLocal.setPen(Qt::NoPen);
    painterLocal.drawRoundedRect(rect().adjusted(2, 2, -2, -2), 4, 4);
}