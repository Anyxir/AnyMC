/* AnyMC Launcher — Accueil : carte de lancement de l'instance selectionnee.
 *
 * Reutilise uniquement des widgets et des icones deja presents dans le projet
 * (aucune ressource externe, aucun mecanisme nouveau).
 *
 * Spec 5.1 : icone 72 px non deformee, badges (version MC, loader, type),
 * dernier lancement, bouton « Jouer » primaire large + Dossier + Modifier.
 */
#pragma once

#include <QWidget>

class BaseInstance;
class ElidedLabel;
class QLabel;
class QPushButton;
class QHBoxLayout;

class PlayCard : public QWidget
{
    Q_OBJECT
public:
    explicit PlayCard(QWidget* parent = nullptr);

    void setInstance(BaseInstance* instance);

signals:
    void playRequested();
    void editRequested();
    void folderRequested();

private:
    QLabel* makeBadge(const QString& text);

    QLabel* m_icon = nullptr;
    ElidedLabel* m_title = nullptr;
    ElidedLabel* m_subtitle = nullptr;
    QHBoxLayout* m_badges = nullptr;
    QLabel* m_lastLaunch = nullptr;
    QPushButton* m_play = nullptr;
    QPushButton* m_folder = nullptr;
    QPushButton* m_edit = nullptr;
};
