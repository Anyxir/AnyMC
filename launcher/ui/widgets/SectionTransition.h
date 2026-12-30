/* AnyMC Launcher — transition animee entre les sections de la coquille.
 *
 * Fondu + leger glissement, court (160 ms) pour rester discret.
 */
#pragma once

#include <QPointer>
#include <QPropertyAnimation>
#include <QStackedWidget>

class SectionTransition : public QStackedWidget
{
    Q_OBJECT
public:
    explicit SectionTransition(QWidget* parent = nullptr);

    void switchTo(int index);

private:
    /*! Termine proprement une animation en cours (nouveau choix pendant). */
    void finishRunningAnimation();

    int m_pendingIndex = -1;
    QPoint m_origin;
    // Une page d instance peut etre detruite en plein fondu.
    QPointer<QWidget> m_animated;
    QPointer<QPropertyAnimation> m_fade;
    QPointer<QPropertyAnimation> m_slide;
};