/* AnyMC Launcher — etat vide partage (spec 3). */
#include "EmptyState.h"

#include "../Motion.h"
#include "../themes/AnyMCStyle.h"

#include <QGraphicsOpacityEffect>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
// Taille de l'icone (hors echelle d'espacement : dimension d'image, le QSS
// ne peut pas la porter).
constexpr int kIconSize = 40;
// Icone attenuee : "muted" de l'etat vide (spec 3).
constexpr double kIconOpacity = 0.55;
// Largeur mini du sous-titre : le layout centre resserre les labels et un
// texte long (etat vide de l'Accueil) perdait sa derniere ligne. Doit rester
// inferieure a la largeur utile du popover des taches (360 - marges), sinon
// le label deborde et le texte est coupe.
constexpr int kSubtitleMinWidth = 290;
}  // namespace

EmptyState::EmptyState(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("emptyState");
    setAttribute(Qt::WA_StyledBackground, true);

    m_layout = new QVBoxLayout(this);
    m_layout->setAlignment(Qt::AlignCenter);
    m_layout->setContentsMargins(32, 32, 32, 32);
    m_layout->setSpacing(8);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setObjectName("emptyStateIcon");
    m_iconLabel->setAlignment(Qt::AlignCenter);
    auto* dimmer = new QGraphicsOpacityEffect(m_iconLabel);
    dimmer->setOpacity(kIconOpacity);
    m_iconLabel->setGraphicsEffect(dimmer);
    m_layout->addWidget(m_iconLabel, 0, Qt::AlignHCenter);

    m_title = new QLabel(this);
    m_title->setObjectName("emptyStateTitle");
    m_title->setAlignment(Qt::AlignCenter);
    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName("emptyStateSubtitle");
    m_subtitle->setAlignment(Qt::AlignCenter);
    m_subtitle->setWordWrap(true);
    m_subtitle->setMinimumWidth(kSubtitleMinWidth);
    m_layout->addWidget(m_title);
    m_layout->addWidget(m_subtitle);

    m_action = nullptr;
    m_secondaryAction = nullptr;
}

void EmptyState::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    // La place de l icone n est connue qu apres la mise en page.
    QTimer::singleShot(0, m_iconLabel, [this]() {
        Motion::slideFrom(m_iconLabel, QPoint(0, 16), 520);
    });
}

void EmptyState::setIcon(const QIcon& icon)
{
    m_iconLabel->setPixmap(icon.pixmap(kIconSize, kIconSize));
    m_iconLabel->setVisible(!icon.isNull());
}

void EmptyState::setTitle(const QString& title)
{
    m_title->setText(title);
    m_title->setVisible(!title.isEmpty());
}

void EmptyState::setSubtitle(const QString& subtitle)
{
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
}

QPushButton* EmptyState::setAction(const QString& text)
{
    clearAction();
    m_action = new QPushButton(text, this);
    AnyMCStyle::setButtonVariant(m_action, AnyMCStyle::ButtonVariant::Primary);
    m_layout->addWidget(m_action, 0, Qt::AlignHCenter);
    m_layout->setSpacing(12);
    return m_action;
}

void EmptyState::clearAction()
{
    if (m_action) {
        m_layout->removeWidget(m_action);
        m_action->deleteLater();
        m_action = nullptr;
    }
}

QPushButton* EmptyState::addSecondaryAction(const QString& text)
{
    clearSecondaryAction();
    m_secondaryAction = new QPushButton(text, this);
    AnyMCStyle::setButtonVariant(m_secondaryAction,
                                 AnyMCStyle::ButtonVariant::Ghost);
    // Sous l'action principale, centree comme elle.
    const int primaryIndex = m_layout->indexOf(m_action);
    m_layout->insertWidget(primaryIndex >= 0 ? primaryIndex + 1
                                             : m_layout->count(),
                           m_secondaryAction, 0, Qt::AlignHCenter);
    return m_secondaryAction;
}

void EmptyState::clearSecondaryAction()
{
    if (m_secondaryAction) {
        m_layout->removeWidget(m_secondaryAction);
        m_secondaryAction->deleteLater();
        m_secondaryAction = nullptr;
    }
}
