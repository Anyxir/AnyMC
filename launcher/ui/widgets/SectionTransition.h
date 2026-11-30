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
    int m_pendingIndex = -1;
};