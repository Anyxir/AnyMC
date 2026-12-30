#include "AnyMCStyle.h"

#include <QCheckBox>
#include <QFontMetrics>
#include <QTimer>
#include <QStyle>
#include <QWidget>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace AnyMCStyle {

namespace {
/*!
 * Animations systeme autorisees ? (spec 2.7 : "systeme Windows desactive").
 * Qt 6.9 n'expose pas QStyleHints::animationDuration() : on lit le parametre
 * Windows SPI_GETCLIENTAREAANIMATION ("Afficher les animations dans
 * Windows"). Hors Windows, on suppose autorise.
 */
bool systemAnimationsEnabled()
{
#ifdef Q_OS_WIN
    BOOL animate = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
    return animate != FALSE;
#else
    return true;
#endif
}
}  // namespace

bool animationsEnabled()
{
    return systemAnimationsEnabled();
}

void repolish(QWidget* widget)
{
    if (!widget) {
        return;
    }
    // Force Qt a reevaluer la feuille de style apres un changement de
    // propriete dynamique : sans cela le rendu attend le survol suivant.
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

void setButtonVariant(QAbstractButton* button, ButtonVariant variant)
{
    if (!button) {
        return;
    }
    const char* value = "default";
    switch (variant) {
        case ButtonVariant::Primary:
            value = "primary";
            break;
        case ButtonVariant::Ghost:
            value = "ghost";
            break;
        case ButtonVariant::Danger:
            value = "danger";
            break;
        case ButtonVariant::Default:
        default:
            value = "default";
            break;
    }
    button->setProperty("variant", QString::fromUtf8(value));
    repolish(button);
}

void setButtonSize(QAbstractButton* button, ButtonSize size)
{
    if (!button) {
        return;
    }
    const char* value = "md";
    switch (size) {
        case ButtonSize::Small:
            value = "sm";
            break;
        case ButtonSize::Large:
            value = "lg";
            break;
        case ButtonSize::Medium:
        default:
            value = "md";
            break;
    }
    button->setProperty("size", QString::fromUtf8(value));
    repolish(button);
}

void makeSectionTitle(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("sectionTitle");
    repolish(label);
}

void makeSectionSubtitle(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("sectionSubtitle");
    repolish(label);
}

void makeHint(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcHint");
    repolish(label);
}

void makeAccentText(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcAccent");
    repolish(label);
}

void makeDangerText(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcDanger");
    repolish(label);
}

void makeMutedText(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcMuted");
    repolish(label);
}

namespace {
// Pastille portee par le texte du badge (spec 3 : jamais la seule couleur).
const QChar kBadgeBullet(0x25CF);  // "●"
}  // namespace

void setBadgeVariant(QLabel* label, BadgeVariant variant)
{
    if (!label) {
        return;
    }
    const char* value = "neutral";
    switch (variant) {
        case BadgeVariant::Success:
            value = "success";
            break;
        case BadgeVariant::Warning:
            value = "warning";
            break;
        case BadgeVariant::Danger:
            value = "danger";
            break;
        case BadgeVariant::Info:
            value = "info";
            break;
        case BadgeVariant::Neutral:
        default:
            value = "neutral";
            break;
    }
    label->setObjectName("badge");
    // Pastille compacte : la politique par defaut d un QLabel la laisse
    // s etirer en hauteur quand la carte a de la place libre.
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    label->setProperty("variant", QString::fromUtf8(value));
    repolish(label);
}

void setBadge(QLabel* label, BadgeVariant variant, const QString& text)
{
    if (!label) {
        return;
    }
    QString shown = text.trimmed();
    // La puce signale un etat (actif, echec...). Une simple etiquette
    // (version, loader, type) se lit deja par son texte.
    const bool isState = variant == BadgeVariant::Success ||
                         variant == BadgeVariant::Warning ||
                         variant == BadgeVariant::Danger;
    if (isState && !shown.isEmpty() && shown.at(0) != kBadgeBullet) {
        shown = QString(kBadgeBullet) + QLatin1Char(' ') + shown;
    }
    label->setText(shown);
    setBadgeVariant(label, variant);
    // Marge de securite : le sizeHint du QLabel ignore le padding QSS
    // (16px + bord) -> texte des pastilles coupe. Differe : au moment de
    // l appel, la police QSS n est pas encore appliquee. Recalcule a chaque
    // appel (texte potentiellement change).
    QTimer::singleShot(0, label, [label]() {
        const int need =
            QFontMetrics(label->font()).horizontalAdvance(label->text()) + 20;
        if (label->minimumWidth() < need)
        {
            label->setMinimumWidth(need);
        }
    });
}

void setAsToggle(QCheckBox* checkbox)
{
    if (!checkbox) {
        return;
    }
    checkbox->setProperty("switch", true);
    repolish(checkbox);
}

void makeSectionHeading(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcSectionHeading");
    repolish(label);
}

void makeCardTitle(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcCardTitle");
    repolish(label);
}

void makeBody(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcBody");
    repolish(label);
}

void makeSecondaryText(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcSecondary");
    repolish(label);
}

void makeLabel(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcLabel");
    repolish(label);
}

void makeCaption(QLabel* label)
{
    if (!label) {
        return;
    }
    label->setObjectName("anymcCaption");
    repolish(label);
}

void startSkeletonPulse(QWidget* widget)
{
    if (!widget) {
        return;
    }
    widget->setProperty("pulse", "low");
    repolish(widget);
    // Reduced-motion (spec 2.7) : pas de pulsation, placeholder statique.
    if (!animationsEnabled()) {
        return;
    }
    auto* timer = new QTimer(widget);
    timer->setInterval(600);
    QObject::connect(timer, &QTimer::timeout, widget, [widget]() {
        const bool high =
            widget->property("pulse").toString() == QLatin1String("high");
        widget->setProperty("pulse", high ? "low" : "high");
        repolish(widget);
    });
    timer->start();
}

}  // namespace AnyMCStyle