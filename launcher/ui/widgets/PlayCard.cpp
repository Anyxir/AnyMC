#include "PlayCard.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "ui/instanceview/InstanceMeta.h"
#include "ui/widgets/ElidedLabel.h"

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
        for (auto* btn : { m_play, m_folder, m_edit })
        {
            const int need =
                QFontMetrics(btn->font()).horizontalAdvance(btn->text()) + (btn == m_play ? 88 : 48);
            btn->setMinimumWidth(need);
        }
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

void PlayCard::setInstance(BaseInstance* instance)
{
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

    const qint64 lastLaunch = instance->lastLaunch();
    if (lastLaunch > 0)
    {
        const auto stamp =
            QLocale::system().toString(QDateTime::fromMSecsSinceEpoch(lastLaunch), QLocale::ShortFormat);
        m_lastLaunch->setText(tr("Dernier lancement : %1").arg(stamp));
        m_lastLaunch->show();
    }
    else
    {
        m_lastLaunch->setText(tr("Jamais lancée"));
        m_lastLaunch->show();
    }

    m_play->setText(tr("Jouer"));
    m_folder->setText(tr("Dossier"));
    m_edit->setText(tr("Modifier l'instance"));
    m_play->setEnabled(true);
    m_folder->setEnabled(true);
    m_edit->setEnabled(true);
}
