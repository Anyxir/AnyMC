/* AnyMC Launcher — bouton avec animation de survol et de pression.
 *
 * L'animation peinte elle-meme le survol : les feuilles de style Qt ne
 * supportent pas les transitions.
 */
#pragma once

#include <QPointer>
#include <QPushButton>

class QPropertyAnimation;

class AnimatedButton : public QPushButton
{
    Q_OBJECT
    Q_PROPERTY(qreal hoverAlpha READ hoverAlpha WRITE setHoverAlpha)

public:
    explicit AnimatedButton(QWidget* parent = nullptr);
    explicit AnimatedButton(const QString& text, QWidget* parent = nullptr);

    qreal hoverAlpha() const
    {
        return m_hoverAlpha;
    }
    void setHoverAlpha(qreal value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void startHover(bool hovered);
    qreal m_hoverAlpha = 0.0;
    // Animation de survol en cours (jamais deux simultanees).
    QPointer<QPropertyAnimation> m_hoverAnim;
};