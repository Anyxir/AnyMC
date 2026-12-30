#include "PlayCard.h"

#include <QFile>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "ui/instanceview/InstanceMeta.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/ElidedLabel.h"

namespace
{
// Allumage : seul mouvement long de l application, joue une fois par partie.
constexpr int kIgniteMs = 700;
constexpr int kExtinguishMs = 280;
constexpr int kIconSize = 42;
constexpr int kDockWidth = 620;
}  // namespace

PlayCard::PlayCard(QWidget* parent) : GlassPanel(999, parent)
{
    setObjectName(QStringLiteral("playCard"));
    setFixedWidth(kDockWidth);
    QFile styleFile(":/themes/anymc_playcard.qss");
    if (styleFile.open(QFile::ReadOnly | QFile::Text))
    {
        setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }
    else
    {
        qWarning() << "AnyMC: feuille de style de la carte introuvable.";
    }

    auto root = new QHBoxLayout(this);
    root->setContentsMargins(kShadow + 18, kShadow + 9, kShadow + 9, kShadow + 9);
    root->setSpacing(8);

    m_icon = new QLabel(this);
    m_icon->setObjectName(QStringLiteral("playCardIcon"));
    m_icon->setFixedSize(kIconSize, kIconSize);
    m_icon->setAlignment(Qt::AlignCenter);
    root->addWidget(m_icon);
    root->addSpacing(6);

    auto column = new QVBoxLayout();
    column->setSpacing(1);
    m_title = new ElidedLabel(this);
    m_title->setObjectName(QStringLiteral("playCardTitle"));
    column->addStretch(1);
    column->addWidget(m_title);
    m_meta = new ElidedLabel(this);
    m_meta->setObjectName(QStringLiteral("playCardMeta"));
    column->addWidget(m_meta);
    column->addStretch(1);
    root->addLayout(column, 1);

    m_edit = new QPushButton(tr("Gérer"), this);
    m_edit->setObjectName(QStringLiteral("playCardEdit"));
    m_edit->setCursor(Qt::PointingHandCursor);
    connect(m_edit, &QPushButton::clicked, this, &PlayCard::editRequested);
    root->addWidget(m_edit);

    m_play = new QPushButton(tr("Jouer"), this);
    m_play->setObjectName(QStringLiteral("playCardPlay"));
    m_play->setCursor(Qt::PointingHandCursor);
    m_play->setIcon(QIcon(QStringLiteral(":/icons/anymc/scalable/ui-play-on-accent.svg")));
    connect(m_play, &QPushButton::clicked, this, &PlayCard::playRequested);
    root->addWidget(m_play);

    // Differe : la police de la feuille de style n est pas encore appliquee.
    QTimer::singleShot(0, this, &PlayCard::fitPlayButton);

    m_light = new QVariantAnimation(this);
    m_light->setStartValue(0.0);
    m_light->setEndValue(1.0);
    m_light->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_light, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        if (m_running)
        {
            m_spread = value.toReal();
            m_glow = 1.0;
        }
        else
        {
            m_glow = 1.0 - value.toReal();
        }
        update();
    });
}

void PlayCard::fitPlayButton()
{
    // Meme largeur dans les deux etats : les boutons voisins ne bougent pas.
    const QFontMetrics metrics(m_play->font());
    m_play->setMinimumWidth(
        qMax(metrics.horizontalAdvance(tr("Jouer")), metrics.horizontalAdvance(tr("Voir la console"))) + 64);
}

void PlayCard::updateMeta()
{
    if (!m_instance)
    {
        m_meta->clear();
        return;
    }
    // Une description plus longue que la version porte un etat (plantage,
    // version cassee) ou un temps de jeu : elle va en infobulle.
    setToolTip(m_instance->getStatusbarDescription());
    if (m_running)
    {
        m_meta->setFullText(tr("Partie en cours"));
        return;
    }
    if (m_instance->hasVersionBroken())
    {
        m_meta->setFullText(m_instance->getStatusbarDescription());
        return;
    }
    const QString stamp = InstanceMeta::lastLaunchStamp(m_instance);
    m_meta->setFullText(
        QStringList{InstanceMeta::versionLabel(m_instance),
                    InstanceMeta::loaderDisplayName(InstanceMeta::loaderLabel(m_instance)),
                    stamp.isEmpty() ? tr("jamais lancée") : stamp}
            .join(QStringLiteral(", ")));
}

void PlayCard::applyRunning(bool running, bool animate)
{
    const bool changed = running != m_running;
    m_running = running;

    // Pendant la partie, le meme bouton ouvre la console (Application::launch).
    m_play->setText(running ? tr("Voir la console") : tr("Jouer"));
    m_play->setIcon(running ? QIcon() : QIcon(QStringLiteral(":/icons/anymc/scalable/ui-play-on-accent.svg")));
    if (m_play->property("running").toBool() != running)
    {
        for (QWidget* widget : { static_cast<QWidget*>(m_play), static_cast<QWidget*>(m_meta) })
        {
            widget->setProperty("running", running);
            AnyMCStyle::repolish(widget);
        }
    }
    fitPlayButton();
    updateMeta();

    if (animate && !changed)
    {
        return;
    }
    m_light->stop();
    if (animate && isVisible() && AnyMCStyle::animationsEnabled())
    {
        m_light->setDuration(running ? kIgniteMs : kExtinguishMs);
        m_light->start();
        return;
    }
    m_spread = running ? 1.0 : 0.0;
    m_glow = running ? 1.0 : 0.0;
    update();
}

void PlayCard::paintEvent(QPaintEvent* event)
{
    GlassPanel::paintEvent(event);
    if (m_glow <= 0.0)
    {
        return;
    }

    // La lumiere part du bouton qui l a declenchee et remplit la carte.
    const QPointF origin = m_play->geometry().center();
    const qreal reach = qMax(QLineF(origin, QPointF(width(), 0)).length(),
                             QLineF(origin, QPointF(0, 0)).length());
    const auto light = [this](qreal alpha) {
        QColor color(0xec, 0xca, 0x7c);
        color.setAlphaF(float(qBound(0.0, alpha * m_glow, 1.0)));
        return color;
    };
    // Lueur au repos : vive pres du bouton, presque nulle au bord. Le front
    // est plus vif et s eteint en arrivant.
    const auto gradient = [&](qreal nearAlpha, qreal farAlpha, qreal frontAlpha) {
        QRadialGradient fill(origin, reach);
        const auto rest = [&](qreal at) { return nearAlpha + (farAlpha - nearAlpha) * at; };
        fill.setColorAt(0.0, light(rest(0.0)));
        if (m_spread >= 1.0)
        {
            fill.setColorAt(1.0, light(rest(1.0)));
            return fill;
        }
        constexpr qreal kFrontWidth = 0.18;
        const qreal front = m_spread * (1.0 - kFrontWidth);
        if (front > 0.0)
        {
            fill.setColorAt(front * 0.6, light(rest(front * 0.6)));
            fill.setColorAt(front, light(rest(front) + frontAlpha * (1.0 - m_spread)));
        }
        // Le bord exterieur du front se fond dans l etat final en arrivant.
        const qreal ahead = rest(1.0) * m_spread * m_spread;
        fill.setColorAt(front + kFrontWidth, light(ahead));
        if (front + kFrontWidth < 1.0)
        {
            fill.setColorAt(1.0, light(0.0));
        }
        return fill;
    };

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(gradient(0.30, 0.06, 0.26));
    painter.setPen(QPen(QBrush(gradient(0.85, 0.45, 0.25)), 1.0));
    painter.drawRoundedRect(glassRect(), glassRadius(), glassRadius());
}

void PlayCard::setInstance(BaseInstance* instance)
{
    if (m_instance != instance)
    {
        if (m_instance)
        {
            disconnect(m_instance, &BaseInstance::runningStatusChanged, this, nullptr);
        }
        m_instance = instance;
        if (instance)
        {
            connect(instance, &BaseInstance::runningStatusChanged, this,
                    [this](bool running) { applyRunning(running, true); });
        }
        // Autre instance : son etat est montre tel quel, sans rejouer
        // l allumage.
        applyRunning(instance && instance->isRunning(), false);
    }

    m_play->setEnabled(instance);
    m_edit->setEnabled(instance);
    updateMeta();
    if (!instance)
    {
        m_icon->clear();
        m_title->setFullText(tr("Choisis une instance"));
        setToolTip(QString());
        return;
    }

    // Les icones integrees font 32 px : gardees telles quelles, le pixel art
    // reste net.
    m_icon->setPixmap(APPLICATION->icons()->getIcon(instance->iconKey()).pixmap(kIconSize, kIconSize));
    m_title->setFullText(instance->name());
}
