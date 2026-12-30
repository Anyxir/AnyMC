/* AnyMC Launcher — apparition animee des dialogues (spec 5.8).
 *
 * Filtre pose sur l'application : tout QDialog de premiere classe
 * (QMessageBox, QWizard, dialogues metiers) passe par la au Show.
 * Fondu 0->1 + glissement 8 px, 180 ms outCubic (spec 2.7).
 * Reduced-motion : aucune animation, affichage immediat.
 */
#pragma once

#include <QObject>

class QEvent;

class DialogAnimator : public QObject
{
    Q_OBJECT
public:
    explicit DialogAnimator(QObject* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};
