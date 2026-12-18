/* AnyMC Launcher — transition animee entre les sections de la coquille.
 *
 * Fondu + leger glissement, court (160 ms) pour rester discret.
 */
#pragma once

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
    class QWidget* m_animated = nullptr;
    class QPropertyAnimation* m_fade = nullptr;
    class QPropertyAnimation* m_slide = nullptr;
};