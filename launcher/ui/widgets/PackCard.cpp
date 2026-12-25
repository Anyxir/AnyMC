#include "PackCard.h"

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "Application.h"
#include "ui/instanceview/InstanceMeta.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/AnimatedButton.h"

namespace
{
// Dimension d'image (comme EmptyState) : hors echelle d'espacement.
constexpr int kIconSize = 48;
constexpr int kIconGlyph = 26;
// Description tronquee a 2 lignes (spec 5.3).
constexpr int kDescLines = 2;
// motion-fast (spec 2.7) : hover 120 ms outCubic.
constexpr int kHoverMs = 120;
// Couleur bordure survol (#4a5659) sur bordure repos #23292c.
constexpr int kHoverBorderR = 0x4a;
constexpr int kHoverBorderG = 0x56;
constexpr int kHoverBorderB = 0x59;
constexpr qreal kCardRadius = 14.0;

QString humanSize(qint64 bytes)
{
    if (bytes >= 1024LL * 1024 * 1024)
    {
        return PackCard::tr("%1 Go").arg(bytes / (1024.0 * 1024 * 1024), 0, 'f', 1);
    }
    if (bytes >= 1024LL * 1024)
    {
        return PackCard::tr("%1 Mo").arg(bytes / (1024.0 * 1024), 0, 'f', 0);
    }
    if (bytes >= 1024)
    {
        return PackCard::tr("%1 Ko").arg(bytes / 1024.0, 0, 'f', 0);
    }
    return PackCard::tr("%1 o").arg(bytes);
}
}  // namespace

PackCard::PackCard(const AnyMCPack& pack, QWidget* parent) : QWidget(parent), m_pack(pack)
{
    setObjectName(QStringLiteral("packCard"));
    setAttribute(Qt::WA_StyledBackground, true);
    // Le style vient de la feuille globale (anymc_theme.qss) : une feuille
    // par widget laissait certaines cartes sans fond peint.

    auto root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    // --- Entete : icone + titre + badges MC/loader/type ---
    auto head = new QHBoxLayout();
    head->setSpacing(12);

    auto iconLabel = new QLabel(this);
    iconLabel->setObjectName(QStringLiteral("packIcon"));
    iconLabel->setFixedSize(kIconSize, kIconSize);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(APPLICATION->getThemedIcon(QStringLiteral("paquet")).pixmap(kIconGlyph, kIconGlyph));
    head->addWidget(iconLabel, 0, Qt::AlignTop);

    auto titleCol = new QVBoxLayout();
    titleCol->setSpacing(4);

    m_title = new QLabel(this);
    m_title->setObjectName(QStringLiteral("packTitle"));
    m_title->setText(m_pack.name);
    titleCol->addWidget(m_title);

    auto badgeRow = new QHBoxLayout();
    badgeRow->setSpacing(6);
    if (!m_pack.minecraftVersion.isEmpty())
    {
        auto* badgeMc = new QLabel(this);
        AnyMCStyle::setBadge(badgeMc, AnyMCStyle::BadgeVariant::Info, m_pack.minecraftVersion);
        badgeRow->addWidget(badgeMc);
    }
    const QString loaderName = InstanceMeta::loaderDisplayName(m_pack.loader);
    const QString loaderText =
        m_pack.loaderVersion.isEmpty() ? loaderName : QString("%1 %2").arg(loaderName, m_pack.loaderVersion);
    if (!loaderText.isEmpty())
    {
        auto* badgeLoader = new QLabel(this);
        AnyMCStyle::setBadge(badgeLoader, AnyMCStyle::BadgeVariant::Neutral, loaderText);
        badgeRow->addWidget(badgeLoader);
    }
    if (!m_pack.packageType.isEmpty())
    {
        auto* badgeType = new QLabel(this);
        AnyMCStyle::setBadge(badgeType, AnyMCStyle::BadgeVariant::Neutral,
                             m_pack.packageType.left(1).toUpper() + m_pack.packageType.mid(1));
        badgeRow->addWidget(badgeType);
    }
    badgeRow->addStretch(1);
    titleCol->addLayout(badgeRow);

    head->addLayout(titleCol, 1);
    root->addLayout(head);

    // --- Description (2 lignes max, spec 5.3) ---
    if (!m_pack.description.isEmpty())
    {
        m_desc = new QLabel(this);
        m_desc->setObjectName(QStringLiteral("packDesc"));
        m_desc->setWordWrap(true);
        m_desc->setText(m_pack.description);
        m_desc->setMaximumHeight(fontMetrics().lineSpacing() * kDescLines + 2);
        root->addWidget(m_desc);
    }

    // --- Meta : version du paquet, taille, SHA courte ---
    m_meta = new QLabel(this);
    m_meta->setObjectName(QStringLiteral("packMeta"));
    m_meta->setText(tr("v%1  •  %2  •  SHA %3")
                        .arg(m_pack.version, humanSize(m_pack.sizeBytes), m_pack.sha256.left(8)));
    root->addWidget(m_meta);

    // --- Ligne d'etat (echec / installe) ---
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("packStatus"));
    m_statusLabel->setVisible(false);
    root->addWidget(m_statusLabel);

    // --- Progression pendant l installation (barre + %) ---
    m_progressRow = new QWidget(this);
    m_progressRow->setObjectName(QStringLiteral("packProgressRow"));
    auto progressRow = new QHBoxLayout(m_progressRow);
    progressRow->setContentsMargins(0, 0, 0, 0);
    progressRow->setSpacing(8);
    m_progress = new QProgressBar(m_progressRow);
    m_progress->setObjectName(QStringLiteral("packProgress"));
    m_progress->setTextVisible(false);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    progressRow->addWidget(m_progress, 1);
    m_progressPct = new QLabel(m_progressRow);
    m_progressPct->setObjectName(QStringLiteral("packMeta"));
    m_progressPct->setText(QStringLiteral("0 %"));
    progressRow->addWidget(m_progressPct);
    m_progressRow->setVisible(false);
    root->addWidget(m_progressRow);

    // Cartes d une meme rangee : la place en trop va au-dessus du pied,
    // jamais entre le titre et les badges.
    root->addStretch(1);

    // --- Pied : action ---
    auto foot = new QHBoxLayout();
    foot->setSpacing(8);
    foot->addStretch(1);
    m_install = new AnimatedButton(this);
    m_install->setObjectName(QStringLiteral("packCardInstall"));
    connect(m_install, &QPushButton::clicked, this, [this]() { emit installRequested(m_pack); });
    foot->addWidget(m_install);
    root->addLayout(foot);

    applyState();
}

void PackCard::setInstallStatus(InstallStatus status, const QString& installedVersion)
{
    m_status = status;
    m_installedVersion = installedVersion;
    m_failed = false;
    setToolTip(QString());
    applyState();
}

void PackCard::setBusy(bool busy)
{
    m_busy = busy;
    if (busy)
    {
        m_failed = false;
        // Indetermine jusqu'au premier signal de progression reseau.
        m_progress->setRange(0, 0);
        m_progressPct->setText(QStringLiteral("0 %"));
    }
    applyState();
}

void PackCard::setProgress(qint64 current, qint64 total)
{
    if (!m_busy || total <= 0)
    {
        return;
    }
    const int pct = int(qMin<qint64>(100, current * 100 / total));
    m_progress->setRange(0, 100);
    m_progress->setValue(pct);
    m_progressPct->setText(tr("%1 %").arg(pct));
}

void PackCard::setInstallFailed(const QString& reason)
{
    m_busy = false;
    m_failed = true;
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    setToolTip(reason);
    applyState();
}

void PackCard::applyState()
{
    // Barre de progression : uniquement pendant l installation.
    m_progressRow->setVisible(m_busy);

    // Ligne d'etat : echec ou version installee (jamais pendant l'installation).
    QString statusText;
    QString statusVariant;
    if (m_failed)
    {
        statusText = tr("Échec de l'installation");
        statusVariant = QStringLiteral("danger");
    }
    else if (m_status != InstallStatus::NotInstalled)
    {
        statusText = tr("✓ Installé v%1").arg(m_installedVersion);
        statusVariant = QStringLiteral("neutral");
    }
    const bool showStatus = !m_busy && !statusText.isEmpty();
    m_statusLabel->setVisible(showStatus);
    if (showStatus)
    {
        m_statusLabel->setText(statusText);
        if (m_statusLabel->property("variant") != statusVariant)
        {
            m_statusLabel->setProperty("variant", statusVariant);
            AnyMCStyle::repolish(m_statusLabel);
        }
    }

    // Bouton d'action : desactive pendant l installation, absent une fois
    // installe (etat neutre + coche, spec 5.3).
    m_install->setVisible(m_busy || m_status != InstallStatus::Installed);
    if (m_busy)
    {
        m_install->setEnabled(false);
        m_install->setText(tr("Installation…"));
        return;
    }
    m_install->setEnabled(true);
    if (m_failed)
    {
        AnyMCStyle::setButtonVariant(m_install, AnyMCStyle::ButtonVariant::Danger);
        m_install->setText(tr("Réessayer"));
    }
    else if (m_status == InstallStatus::UpdateAvailable)
    {
        AnyMCStyle::setButtonVariant(m_install, AnyMCStyle::ButtonVariant::Primary);
        m_install->setText(tr("Mettre à jour"));
    }
    else
    {
        AnyMCStyle::setButtonVariant(m_install, AnyMCStyle::ButtonVariant::Primary);
        m_install->setText(tr("Installer"));
    }
}

void PackCard::enterEvent(QEnterEvent* event)
{
    QWidget::enterEvent(event);
    startHover(true);
}

void PackCard::leaveEvent(QEvent* event)
{
    QWidget::leaveEvent(event);
    startHover(false);
}

void PackCard::startHover(bool hovered)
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

void PackCard::paintEvent(QPaintEvent* event)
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
