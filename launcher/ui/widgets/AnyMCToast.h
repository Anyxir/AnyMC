/* AnyMC Launcher — toasts (notifications éphémères, spec 3).
 *
 * Hôte transparent taille de sa pile, ancré en bas à droite de la fenêtre.
 * Aucune couleur ici : le rendu vient de anymc_controls.qss (#toast*).
 */
#pragma once

#include <QWidget>

class QEvent;
class QFrame;
class QResizeEvent;
class QVBoxLayout;

class AnyMCToast : public QWidget
{
    Q_OBJECT
public:
    /*! `parent` doit être la fenêtre principale (ancrage + redimensionnement). */
    explicit AnyMCToast(QWidget* parent = nullptr);

    void showSuccess(const QString& message);
    void showError(const QString& message);
    void showInfo(const QString& message);
    void showWarning(const QString& message);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void enqueue(const char* variant, const char* iconName,
                 const QString& message, int autoCloseMs);
    void restack();
    /*! Entree : glissement depuis le bord + fondu (spec 6). */
    void animateIn(QFrame* toast);
    void dismiss(QFrame* toast);

    QVBoxLayout* m_layout;
};
