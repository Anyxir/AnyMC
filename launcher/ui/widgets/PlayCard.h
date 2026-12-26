/* AnyMC Launcher — Accueil : carte de lancement de l'instance selectionnee.
 *
 * Reutilise uniquement des widgets et des icones deja presents dans le projet
 * (aucune ressource externe, aucun mecanisme nouveau).
 *
 * Spec 5.1 : icone 72 px non deformee, badges (version MC, loader, type),
 * dernier lancement, bouton « Jouer » primaire large + Dossier + Modifier.
 */
#pragma once

#include <QPointer>
#include <QWidget>

class BaseInstance;
class ElidedLabel;
class QLabel;
class QPushButton;
class QHBoxLayout;
class QVariantAnimation;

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

protected:
    /*! Lumiere de lancement, entre le fond QSS et le contenu. */
    void paintEvent(QPaintEvent* event) override;

private:
    /*! Bouton, ligne d etat et lumiere selon que le jeu tourne ou non. */
    void applyRunning(bool running, bool animate);
    void fitPlayButton();
    void updateLastLaunch();

    QPointer<BaseInstance> m_instance;
    bool m_running = false;
    // Allumage : front de lumiere parti du bouton (0..1), puis intensite de
    // la lueur qui reste tant que le jeu tourne (0..1). Rien ne boucle.
    QVariantAnimation* m_light = nullptr;
    qreal m_spread = 0.0;
    qreal m_glow = 0.0;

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
