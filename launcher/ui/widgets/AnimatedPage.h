/* AnyMC Launcher — page avec animation d'entree.
 *
 * Effet : fondu + montee au premier affichage. Court (180 ms) pour rester
 * discret et ne jamais ralentir la navigation.
 */
#pragma once

#include <QWidget>

class QPropertyAnimation;
class QGraphicsOpacityEffect;

class AnimatedPage : public QWidget
{
    Q_OBJECT
public:
    explicit AnimatedPage(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    bool m_animated = false;
    QGraphicsOpacityEffect* m_effect = nullptr;
    QPropertyAnimation* m_fade = nullptr;
    QPropertyAnimation* m_slide = nullptr;
};