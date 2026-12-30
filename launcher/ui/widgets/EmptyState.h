/* AnyMC Launcher — etat vide partage (spec 3).
 *
 * Icone SF attenuee + titre + sous-titre + action optionnelle. Reutilise
 * sur les 5 sections (Accueil vide, Instances vide, Decouvrir injoignable,
 * Comptes vide, etc.). Aucune couleur en dur ici : le rendu vient de
 * anymc_controls.qss (#emptyState*).
 */
#pragma once

#include <QWidget>

class QIcon;
class QLabel;
class QPushButton;
class QVBoxLayout;

class EmptyState : public QWidget
{
    Q_OBJECT

public:
    explicit EmptyState(QWidget* parent = nullptr);

    /*! Icone du theme (QIcon::fromTheme), affichee attenuee. */
    void setIcon(const QIcon& icon);
    void setTitle(const QString& title);
    void setSubtitle(const QString& subtitle);
    /*! Ajoute l'action principale (bouton primaire) et la renvoie. */
    QPushButton* setAction(const QString& text);
    /*! Retire l'action si presente. */
    void clearAction();
    /*! Ajoute l'action secondaire (bouton fantome) et la renvoie. */
    QPushButton* addSecondaryAction(const QString& text);
    /*! Retire l'action secondaire si presente. */
    void clearSecondaryAction();

protected:
    void showEvent(QShowEvent* event) override;

private:
    QVBoxLayout* m_layout;
    QLabel* m_iconLabel;
    QLabel* m_title;
    QLabel* m_subtitle;
    QPushButton* m_action;
    QPushButton* m_secondaryAction;
};
