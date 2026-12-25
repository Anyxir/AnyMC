#include "AccountCard.h"

#include <QEnterEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "Application.h"
#include "minecraft/auth/AccountList.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/AnimatedButton.h"

namespace
{
// Dimension d avatar (spec 5.4) : pastille ou face du skin, echelle fixe.
constexpr int kAvatarSize = 48;
// motion-fast (spec 2.7) : hover 120 ms outCubic.
constexpr int kHoverMs = 120;
// Couleurs bordure carte : repos (QSS #23292c) -> survol (#4a5659).
constexpr int kHoverBorderR = 0x4a;
constexpr int kHoverBorderG = 0x56;
constexpr int kHoverBorderB = 0x59;
constexpr qreal kCardRadius = 14.0;
}  // namespace

AccountCard::AccountCard(const MinecraftAccountPtr& account, QWidget* parent)
    : QWidget(parent), m_account(account)
{
    setObjectName(QStringLiteral("accountCard"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    // --- Entete : avatar (skin si dispo, sinon pastille initiale) ---
    auto head = new QHBoxLayout();
    head->setSpacing(12);

    auto avatar = new QLabel(this);
    avatar->setObjectName(QStringLiteral("accountAvatar"));
    avatar->setFixedSize(kAvatarSize, kAvatarSize);
    avatar->setAlignment(Qt::AlignCenter);
    const QPixmap face = m_account->getFace();
    if (!face.isNull())
    {
        avatar->setPixmap(face.scaled(kAvatarSize, kAvatarSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    else
    {
        // Pastille initiale : premiere lettre du pseudo (spec 5.4).
        avatar->setText(m_account->profileName().left(1).toUpper());
        avatar->setProperty("initial", true);
    }
    head->addWidget(avatar, 0, Qt::AlignTop);

    // --- Pseudo + badges type / Actif ---
    auto titleCol = new QVBoxLayout();
    titleCol->setSpacing(6);
    auto* name = new QLabel(m_account->profileName(), this);
    name->setObjectName(QStringLiteral("accountName"));
    // Marge : sizeHint pris avant la police QSS (12pt Black) -> pseudo coupe.
    QTimer::singleShot(0, name, [name]() {
        const int need =
            QFontMetrics(name->font()).horizontalAdvance(name->text()) + 8;
        if (name->minimumWidth() < need)
        {
            name->setMinimumWidth(need);
        }
    });
    titleCol->addWidget(name);

    auto badgeRow = new QHBoxLayout();
    badgeRow->setSpacing(6);
    auto* typeBadge = new QLabel(this);
    QString typeText;
    auto typeVariant = AnyMCStyle::BadgeVariant::Neutral;
    if (m_account->isMSA())
    {
        typeText = tr("Microsoft");
        typeVariant = AnyMCStyle::BadgeVariant::Info;
    }
    else if (m_account->isOffline())
    {
        typeText = tr("Hors ligne");
    }
    else
    {
        typeText = m_account->typeString();
        if (!typeText.isEmpty())
        {
            typeText[0] = typeText[0].toUpper();
        }
    }
    AnyMCStyle::setBadge(typeBadge, typeVariant, typeText);
    badgeRow->addWidget(typeBadge);

    m_activeBadge = new QLabel(this);
    AnyMCStyle::setBadge(m_activeBadge, AnyMCStyle::BadgeVariant::Success, tr("Actif"));
    m_activeBadge->setVisible(false);
    badgeRow->addWidget(m_activeBadge);
    badgeRow->addStretch(1);
    titleCol->addLayout(badgeRow);
    head->addLayout(titleCol, 1);
    root->addLayout(head);

    // --- Statut d authentification ---
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("accountStatus"));
    root->addWidget(m_status);

    root->addStretch(1);

    // --- Pied : Activer / Modifier | Supprimer ---
    auto foot = new QHBoxLayout();
    foot->setSpacing(8);
    m_activate = new AnimatedButton(tr("Activer"), this);
    AnyMCStyle::setButtonVariant(m_activate, AnyMCStyle::ButtonVariant::Primary);
    connect(m_activate, &QPushButton::clicked, this, [this]() { emit activateRequested(); });
    foot->addWidget(m_activate);

    auto* edit = new AnimatedButton(tr("Modifier"), this);
    AnyMCStyle::setButtonVariant(edit, AnyMCStyle::ButtonVariant::Ghost);
    connect(edit, &QPushButton::clicked, this, [this]() { emit editRequested(); });
    foot->addWidget(edit);
    foot->addStretch(1);

    m_remove = new AnimatedButton(tr("Supprimer"), this);
    AnyMCStyle::setButtonVariant(m_remove, AnyMCStyle::ButtonVariant::Danger);
    connect(m_remove, &QPushButton::clicked, this, [this]() { emit removeRequested(); });
    foot->addWidget(m_remove);
    root->addLayout(foot);

    refresh();
}

void AccountCard::refresh()
{
    // Badge Actif + bouton Activer (spec 5.4).
    const auto active = APPLICATION->accounts()->defaultAccount();
    const bool isActive = active && active.get() == m_account.get();
    m_activeBadge->setVisible(isActive);
    m_activate->setEnabled(!isActive);

    // Statut d authentification : meme vocabulaire que AccountList::data().
    QString text;
    QString variant = QStringLiteral("neutral");
    switch (m_account->accountState())
    {
        case AccountState::Online:
            text = tr("Prêt");
            variant = QStringLiteral("success");
            break;
        case AccountState::Offline:
            text = tr("Hors ligne");
            break;
        case AccountState::Working:
            text = tr("Vérification en cours…");
            variant = QStringLiteral("info");
            break;
        case AccountState::Errored:
            text = tr("Erreur d'authentification");
            variant = QStringLiteral("danger");
            break;
        case AccountState::Expired:
            text = tr("Session expirée");
            variant = QStringLiteral("danger");
            break;
        case AccountState::Disabled:
            text = tr("Désactivé");
            break;
        case AccountState::Gone:
            text = tr("Compte supprimé");
            variant = QStringLiteral("danger");
            break;
        case AccountState::Unchecked:
        default:
            text = tr("Non vérifié");
            break;
    }
    m_status->setText(text);
    if (m_status->property("variant") != variant)
    {
        m_status->setProperty("variant", variant);
        AnyMCStyle::repolish(m_status);
    }
    const QString error = m_account->lastError();
    m_status->setToolTip(error);

    // Suppression bloque pendant une tache sur le compte (meme regle que la
    // page de gestion existante : actionRemove desactive si isActive).
    m_remove->setEnabled(!m_account->isActive());
}

void AccountCard::enterEvent(QEnterEvent* event)
{
    QWidget::enterEvent(event);
    startHover(true);
}

void AccountCard::leaveEvent(QEvent* event)
{
    QWidget::leaveEvent(event);
    startHover(false);
}

void AccountCard::startHover(bool hovered)
{
    // Reduced-motion (spec 2.7) : etat immediat, aucun fondu.
    if (!AnyMCStyle::animationsEnabled())
    {
        m_hoverT = hovered ? 1.0 : 0.0;
        update();
        return;
    }
    if (m_hoverAnim)
    {
        m_hoverAnim->stop();
    }
    else
    {
        m_hoverAnim = new QVariantAnimation(this);
        m_hoverAnim->setDuration(kHoverMs);
        m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_hoverAnim, &QVariantAnimation::valueChanged, this,
                [this](const QVariant& value) {
                    m_hoverT = value.toReal();
                    update();
                });
    }
    m_hoverAnim->setStartValue(m_hoverT);
    m_hoverAnim->setEndValue(hovered ? 1.0 : 0.0);
    m_hoverAnim->start();
}

void AccountCard::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    if (m_hoverT <= 0.0)
    {
        return;
    }
    // Bordure de survol en fondu par-dessus la bordure QSS repos :
    // #4a5659 opaque a opacite t = melange exact vers la couleur survol.
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QColor border(kHoverBorderR, kHoverBorderG, kHoverBorderB);
    border.setAlphaF(m_hoverT);
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(0.5, 0.5, width() - 1.0, height() - 1.0),
                            kCardRadius, kCardRadius);
}
