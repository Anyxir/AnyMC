/* AnyMC Launcher — dock de lancement : l'instance choisie, « Gérer » et
 * « Jouer », dans une pilule de verre en bas de la page Jouer.
 */
#pragma once

#include <QPointer>

#include "ui/widgets/Glass.h"

class BaseInstance;
class ElidedLabel;
class QLabel;
class QPushButton;
class QVariantAnimation;

class PlayCard : public GlassPanel
{
    Q_OBJECT
public:
    explicit PlayCard(QWidget* parent = nullptr);

    void setInstance(BaseInstance* instance);

signals:
    void playRequested();
    void editRequested();

protected:
    /*! Lumiere de lancement, entre le verre et le contenu. */
    void paintEvent(QPaintEvent* event) override;

private:
    /*! Bouton, ligne d etat et lumiere selon que le jeu tourne ou non. */
    void applyRunning(bool running, bool animate);
    void fitPlayButton();
    void updateMeta();

    QPointer<BaseInstance> m_instance;
    bool m_running = false;
    // Allumage : front de lumiere parti du bouton (0..1), puis intensite de
    // la lueur qui reste tant que le jeu tourne (0..1). Rien ne boucle.
    QVariantAnimation* m_light = nullptr;
    qreal m_spread = 0.0;
    qreal m_glow = 0.0;

    QLabel* m_icon = nullptr;
    ElidedLabel* m_title = nullptr;
    ElidedLabel* m_meta = nullptr;
    QPushButton* m_play = nullptr;
    QPushButton* m_edit = nullptr;
};
