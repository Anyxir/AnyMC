#pragma once

#include <QWidget>
#include <QString>

#include "minecraft/auth/MinecraftAccount.h"

class QLabel;
class AnimatedButton;
class QEnterEvent;
class QPaintEvent;
class QVariantAnimation;

/** Carte de compte de la page Comptes (spec 5.4).
 *
 *  Grille verticale : avatar (skin si dispo, sinon pastille initiale),
 *  pseudo, badge type (Microsoft / Offline / Authlib Injector), badge
 *  « Actif » (accent) sur le compte actif, statut d authentification,
 *  actions :
 *   - Activer (primaire, desactive si deja actif)
 *   - Modifier (ghost) -> ecran de gestion existant
 *   - Supprimer (danger, confirmation portee par la page)
 *
 *  La carte ne touche jamais a l auth : elle emit, la page appelle les
 *  dialogues / AccountList existants (flux inchange).
 */
class AccountCard : public QWidget
{
    Q_OBJECT
public:
    explicit AccountCard(const MinecraftAccountPtr& account, QWidget* parent = nullptr);

    MinecraftAccountPtr account() const { return m_account; }

    // Resynchronise badge Actif, bouton Activer et statut depuis l etat
    // courant du compte (appelle par la page sur chaque signal de liste).
    void refresh();

signals:
    void activateRequested();
    void editRequested();
    void removeRequested();

protected:
    // Survol anime 120 ms (spec 6) : bordure fond de #3a3a3a a #4a4a4a.
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void startHover(bool hovered);

    MinecraftAccountPtr m_account;

    QLabel* m_activeBadge = nullptr;
    QLabel* m_status = nullptr;
    AnimatedButton* m_activate = nullptr;
    AnimatedButton* m_remove = nullptr;
    // 0 = repos, 1 = survol complet ; anime par m_hoverAnim.
    qreal m_hoverT = 0.0;
    QVariantAnimation* m_hoverAnim = nullptr;
};
