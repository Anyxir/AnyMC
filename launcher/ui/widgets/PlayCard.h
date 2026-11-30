/* AnyMC Launcher — Accueil : carte de lancement de l'instance selectionnee.
 *
 * Reutilise uniquement des widgets et des icones deja presents dans le projet
 * (aucune ressource externe, aucun mecanisme nouveau).
 */
#pragma once

#include <QWidget>

class BaseInstance;
class QLabel;
class QPushButton;

class PlayCard : public QWidget
{
    Q_OBJECT
public:
    explicit PlayCard(QWidget* parent = nullptr);

    void setInstance(BaseInstance* instance);

signals:
    void playRequested();
    void editRequested();

private:
    QLabel* m_icon = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_subtitle = nullptr;
    QLabel* m_details = nullptr;
    QPushButton* m_play = nullptr;
    QPushButton* m_edit = nullptr;
};