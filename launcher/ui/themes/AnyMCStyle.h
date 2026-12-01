/* AnyMC Launcher — helpers du design system.
 *
 * Les variantes visuelles des boutons et la hierarchie typographique des
 * labels sont pilotees par des proprietes dynamiques (QSS : [variant=...],
 * objectName). Ce namespace les pose et force le re-polish immediat.
 */
#pragma once

#include <QAbstractButton>
#include <QLabel>
#include <QString>

class QWidget;

namespace AnyMCStyle {

enum class ButtonVariant {
    Default,  // bouton neutre (fond surface-4)
    Primary,  // action principale, fond accent
    Ghost,    // action secondaire, fond transparent
    Danger    // action destructive
};

enum class ButtonSize {
    Small,
    Medium,
    Large
};

void setButtonVariant(QAbstractButton* button, ButtonVariant variant);
void setButtonSize(QAbstractButton* button, ButtonSize size);

void makeSectionTitle(QLabel* label);
void makeSectionSubtitle(QLabel* label);
void makeHint(QLabel* label);
void makeAccentText(QLabel* label);
void makeDangerText(QLabel* label);
void makeMutedText(QLabel* label);

// Re-polish d'un widget apres changement de propriete dynamique.
void repolish(QWidget* widget);

}  // namespace AnyMCStyle