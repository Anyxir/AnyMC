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
class QCheckBox;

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

// Variante d'un badge / pastille (spec 3 : texte + pastille, jamais la
// seule couleur portee par le fond).
enum class BadgeVariant {
    Success,
    Warning,
    Danger,
    Info,
    Neutral
};

void setButtonVariant(QAbstractButton* button, ButtonVariant variant);
void setButtonSize(QAbstractButton* button, ButtonSize size);

// Badge : variante + texte ; la pastille "● " est prepolee si absente.
void setBadge(QLabel* label, BadgeVariant variant, const QString& text);
void setBadgeVariant(QLabel* label, BadgeVariant variant);

// Transforme une QCheckBox en bascule (toggle) : pilote [switch=...] du QSS.
void setAsToggle(QCheckBox* checkbox);

void makeSectionTitle(QLabel* label);
void makeSectionSubtitle(QLabel* label);
void makeHint(QLabel* label);
void makeAccentText(QLabel* label);
void makeDangerText(QLabel* label);
void makeMutedText(QLabel* label);

// Roles typographiques spec 2.6 (pose en objectName, taille en QSS).
void makeSectionHeading(QLabel* label);
void makeCardTitle(QLabel* label);
void makeBody(QLabel* label);
void makeSecondaryText(QLabel* label);
void makeLabel(QLabel* label);
void makeCaption(QLabel* label);

// Skeleton : pulsation 1,2 s (600 ms par palier) ; coupee si les animations
// systeme sont desactivees (spec 2.7, SPI_GETCLIENTAREAANIMATION sous
// Windows). Le timer est enfant du widget : il meurt avec lui.
void startSkeletonPulse(QWidget* widget);

// Re-polish d'un widget apres changement de propriete dynamique.
void repolish(QWidget* widget);

/*! Animations systeme autorisees ? (spec 2.7 : reduced-motion.) */
bool animationsEnabled();

}  // namespace AnyMCStyle