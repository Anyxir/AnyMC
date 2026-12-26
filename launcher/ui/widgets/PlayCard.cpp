#include "PlayCard.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadialGradient>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QtMath>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "ui/instanceview/InstanceMeta.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/ElidedLabel.h"

namespace
{
// Allumage : seul mouvement long de l application, joue une fois par partie.
constexpr int kIgniteMs = 700;
constexpr int kExtinguishMs = 280;
// Rayon de #playCard (anymc_playcard.qss).
constexpr qreal kCardRadius = 16.0;
}  // namespace

PlayCard::PlayCard(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("playCard"));
    setAttribute(Qt::WA_StyledBackground, true);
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
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(24);

    m_icon = new QLabel(this);
    m_icon->setObjectName(QStringLiteral("playCardIcon"));
    m_icon->setFixedSize(104, 104);
    m_icon->setAlignment(Qt::AlignCenter);
    root->addWidget(m_icon, 0, Qt::AlignTop);

    auto column = new QVBoxLayout();
    column->setSpacing(8);

    m_title = new ElidedLabel(this);
    m_title->setObjectName(QStringLiteral("playCardTitle"));
    column->addWidget(m_title);

    m_subtitle = new ElidedLabel(this);
    m_subtitle->setObjectName(QStringLiteral("playCardSubtitle"));
    column->addWidget(m_subtitle);

    // Badges version MC / loader / type (spec 5.1) : rangee de pastilles.
    m_badges = new QHBoxLayout();
    m_badges->setSpacing(6);
    m_badges->setObjectName(QStringLiteral("playBadges"));
    column->addLayout(m_badges);

    m_lastLaunch = new QLabel(this);
    m_lastLaunch->setObjectName(QStringLiteral("playLastLaunch"));
    column->addWidget(m_lastLaunch);
    column->addSpacing(8);

    auto actions = new QHBoxLayout();
    actions->setSpacing(8);

    m_play = new QPushButton(this);
    m_play->setObjectName(QStringLiteral("playCardPlay"));
    m_play->setDefault(true);
    connect(m_play, &QPushButton::clicked, this, &PlayCard::playRequested);
    m_play->setCursor(Qt::PointingHandCursor);
    m_play->setIcon(QIcon(QStringLiteral(":/icons/anymc/scalable/ui-play-on-accent.svg")));
    actions->addWidget(m_play);

    m_folder = new QPushButton(this);
    m_folder->setObjectName(QStringLiteral("playCardFolder"));
    connect(m_folder, &QPushButton::clicked, this, &PlayCard::folderRequested);
    actions->addWidget(m_folder);

    m_edit = new QPushButton(this);
    m_edit->setObjectName(QStringLiteral("playCardEdit"));
    connect(m_edit, &QPushButton::clicked, this, &PlayCard::editRequested);
    actions->addWidget(m_edit);
    actions->addStretch(1);

    column->addLayout(actions);
    column->addStretch(1);

    root->addLayout(column, 1);

    // Etat vide de la carte : rien a lancer pour l instant.
    m_play->setText(tr("Jouer"));
    m_folder->setText(tr("Dossier"));
    m_edit->setText(tr("Modifier l'instance"));
    m_play->setEnabled(false);
    m_folder->setEnabled(false);
    m_edit->setEnabled(false);
    // Marge de securite : le sizeHint du QPushButton ignore le padding QSS
    // (16px + bord) -> "Dossier"/"Modifier l'instance" etaient coupes. Differe
    // : au moment de la creation, la police QSS n est pas encore appliquee.
    QTimer::singleShot(0, this, [this]() {
        for (auto* btn : { m_folder, m_edit })
        {
            const int need = QFontMetrics(btn->font()).horizontalAdvance(btn->text()) + 48;
            btn->setMinimumWidth(need);
        }
        fitPlayButton();
    });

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

QLabel* PlayCard::makeBadge(const QString& text)
{
    auto* badge = new QLabel(text, this);
    badge->setObjectName(QStringLiteral("playBadge"));
    badge->setAlignment(Qt::AlignCenter);
    // Pastille compacte : sans Fixed, la pastille s etire sur toute la
    // rangee et ressemble a un champ de saisie.
    badge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Marge de securite : le sizeHint du QLabel sous-estime le rendu reel
    // (padding QSS + gras) -> le texte des pastilles etait coupe. On
    // recalcule apres polish, quand la police QSS est effective.
    QTimer::singleShot(0, badge, [badge]() {
        const int need =
            QFontMetrics(badge->font()).horizontalAdvance(badge->text()) + 22;
        if (badge->width() < need)
            badge->setFixedWidth(need);
    });
    return badge;
}

void PlayCard::fitPlayButton()
{
    // Meme largeur dans les deux etats : les boutons voisins ne bougent pas.
    const QFontMetrics metrics(m_play->font());
    m_play->setMinimumWidth(
        qMax(metrics.horizontalAdvance(tr("Jouer")), metrics.horizontalAdvance(tr("Voir la console"))) + 64);
}

void PlayCard::updateLastLaunch()
{
    if (!m_instance)
    {
        m_lastLaunch->clear();
        return;
    }
    if (m_running)
    {
        m_lastLaunch->setText(tr("Partie en cours"));
        return;
    }
    const qint64 lastLaunch = m_instance->lastLaunch();
    if (lastLaunch > 0)
    {
        const auto stamp =
            QLocale::system().toString(QDateTime::fromMSecsSinceEpoch(lastLaunch), QLocale::ShortFormat);
        m_lastLaunch->setText(tr("Dernier lancement : %1").arg(stamp));
    }
    else
    {
        m_lastLaunch->setText(tr("Jamais lancée"));
    }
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
        for (QWidget* widget : { static_cast<QWidget*>(m_play), static_cast<QWidget*>(m_lastLaunch) })
        {
            widget->setProperty("running", running);
            AnyMCStyle::repolish(widget);
        }
    }
    fitPlayButton();
    updateLastLaunch();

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
    QWidget::paintEvent(event);
    if (m_glow <= 0.0)
    {
        return;
    }

    // La lumiere part du bouton qui l a declenchee et remplit la carte.
    const QPointF origin = m_play->geometry().center();
    const qreal reach = qMax(QLineF(origin, QPointF(width(), 0)).length(),
                             QLineF(origin, QPointF(0, 0)).length());
    const auto light = [this](qreal alpha) {
        QColor color(0x1b, 0xd9, 0x6a);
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
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(gradient(0.20, 0.04, 0.22));
    painter.setPen(QPen(QBrush(gradient(0.75, 0.40, 0.25)), 1.0));
    painter.drawRoundedRect(box, kCardRadius, kCardRadius);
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

    // Les badges sont reconstruits a chaque instance.
    while (m_badges->count() > 0)
    {
        auto* item = m_badges->takeAt(0);
        if (auto* widget = item->widget())
        {
            widget->deleteLater();
        }
        delete item;
    }

    if (!instance)
    {
        m_icon->clear();
        m_title->setFullText(tr("Aucune instance sélectionnée"));
        m_subtitle->setFullText(tr("Choisissez une instance dans la page Instances pour la lancer."));
        m_subtitle->show();
        m_lastLaunch->clear();
        m_play->setEnabled(false);
        m_folder->setEnabled(false);
        m_edit->setEnabled(false);
        return;
    }

    // Les icones integrees font 32 px : agrandies au plus proche voisin, le
    // pixel art reste net ; les images plus grandes sont lissees.
    QPixmap icon = APPLICATION->icons()->getIcon(instance->iconKey()).pixmap(72, 72);
    if (!icon.isNull() && icon.width() < 72 && icon.height() < 72)
    {
        const bool pixelArt = icon.width() <= 32 && icon.height() <= 32;
        icon = icon.scaled(pixelArt ? QSize(64, 64) : QSize(72, 72), Qt::KeepAspectRatio,
                           pixelArt ? Qt::FastTransformation : Qt::SmoothTransformation);
    }
    m_icon->setPixmap(icon);
    m_title->setFullText(instance->name());
    // « Minecraft 1.21 » seul repete la pastille de version : la ligne ne
    // sert que si elle ajoute un temps de jeu ou un etat (plantage).
    const QString description = instance->getStatusbarDescription();
    m_subtitle->setFullText(description);
    m_subtitle->setVisible(description.contains(QLatin1Char(',')) || instance->hasVersionBroken());

    // Badges : version Minecraft, loader, type (pack gere ou instance).
    QStringList badges;
    QString loaderText;
    QString mcVersion;
    auto mcInstance = dynamic_cast<MinecraftInstance*>(instance);
    if (mcInstance && mcInstance->getPackProfile())
    {
        auto profile = mcInstance->getPackProfile();
        auto mc = profile->getComponent("net.minecraft");
        if (mc)
        {
            mcVersion = mc->getVersion().isEmpty() ? mc->getName() : mc->getVersion();
        }
        auto loaders = profile->getModLoaders();
        if (loaders != ModAPI::Unspecified)
        {
            QStringList names;
            const ModAPI::ModLoaderType all[] = {ModAPI::Forge, ModAPI::NeoForge, ModAPI::Fabric,
                                                 ModAPI::Quilt, ModAPI::LiteLoader, ModAPI::Cauldron};
            for (auto type : all)
            {
                if (loaders.testFlag(type))
                {
                    names << ModAPI::getModLoaderString(type);
                }
            }
            loaderText = InstanceMeta::loaderDisplayName(names.join(" + "));
        }
    }
    if (!mcVersion.isEmpty())
    {
        badges << mcVersion;
    }
    if (!loaderText.isEmpty())
    {
        badges << loaderText;
    }
    badges << (instance->isManagedPack() ? instance->getManagedPackType() : tr("Instance"));
    for (const auto& text : badges)
    {
        m_badges->addWidget(makeBadge(text));
    }
    m_badges->addStretch(1);

    updateLastLaunch();

    m_folder->setText(tr("Dossier"));
    m_edit->setText(tr("Modifier l'instance"));
    m_play->setEnabled(true);
    m_folder->setEnabled(true);
    m_edit->setEnabled(true);
}
