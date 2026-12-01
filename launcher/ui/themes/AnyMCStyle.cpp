#include "AnyMCStyle.h"

#include <QStyle>
#include <QWidget>

namespace AnyMCStyle {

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

}  // namespace AnyMCStyle