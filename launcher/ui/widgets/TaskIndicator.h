/* AnyMC Launcher — indicateur de tâches de la sidebar (spec 3).
 *
 * Bouton « Tâches » + compteur dans la sidebar ; clic = popover listant les
 * tâches suivies par TaskFeedbackModel (lignes DownloadRow réutilisées).
 * Remplace l'écran « Téléchargements » supprimé au Jalon 2 : le moteur
 * (startTask/taskEnd, Task, NetJob) est inchangé.
 */
#pragma once

#include <QWidget>

class QEvent;
class QFrame;
class QGraphicsOpacityEffect;
class QLabel;
class QPushButton;
class QVariantAnimation;
class QVBoxLayout;
class TaskFeedbackModel;
class EmptyState;

class TaskIndicator : public QWidget
{
    Q_OBJECT
public:
    explicit TaskIndicator(TaskFeedbackModel* model, QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildPopover();
    void positionPopover();
    void refresh();

    TaskFeedbackModel* m_model;
    QPushButton* m_button;
    QLabel* m_count;
    // Pastille pulsante du compteur (spec 6) : null si reduced-motion.
    QGraphicsOpacityEffect* m_badgeEffect = nullptr;
    QVariantAnimation* m_badgeAnim = nullptr;
    QFrame* m_popover = nullptr;
    QVBoxLayout* m_rows = nullptr;
    QWidget* m_rowsHost = nullptr;
    EmptyState* m_empty = nullptr;
};
