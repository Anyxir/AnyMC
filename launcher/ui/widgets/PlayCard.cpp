#include "PlayCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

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
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    m_icon = new QLabel(this);
    m_icon->setObjectName(QStringLiteral("playCardIcon"));
    m_icon->setFixedSize(96, 96);
    m_icon->setAlignment(Qt::AlignCenter);
    root->addWidget(m_icon, 0, Qt::AlignTop);

    auto column = new QVBoxLayout();
    column->setSpacing(6);

    m_title = new QLabel(this);
    m_title->setObjectName(QStringLiteral("playCardTitle"));
    column->addWidget(m_title);

    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName(QStringLiteral("playCardSubtitle"));
    column->addWidget(m_subtitle);

    m_details = new QLabel(this);
    m_details->setObjectName(QStringLiteral("playCardDetails"));
    m_details->setWordWrap(true);
    column->addWidget(m_details);

    auto actions = new QHBoxLayout();
    actions->setSpacing(8);

    m_play = new QPushButton(this);
    m_play->setObjectName(QStringLiteral("playCardPlay"));
    m_play->setDefault(true);
    connect(m_play, &QPushButton::clicked, this, &PlayCard::playRequested);
    actions->addWidget(m_play);

    m_edit = new QPushButton(this);
    m_edit->setObjectName(QStringLiteral("playCardEdit"));
    connect(m_edit, &QPushButton::clicked, this, &PlayCard::editRequested);
    actions->addWidget(m_edit);

    actions->addStretch(1);
    column->addLayout(actions);
    column->addStretch(1);

    root->addLayout(column, 1);
}

void PlayCard::setInstance(BaseInstance* instance)
{
    if (!instance)
    {
        m_icon->clear();
        m_title->setText(tr("Aucune instance selectionnee"));
        m_subtitle->setText(tr("Choisis une instance dans la page Instances pour la lancer."));
        m_details->clear();
        m_play->setText(tr("Lancer"));
        m_edit->setText(tr("Modifier l'instance"));
        m_play->setEnabled(false);
        m_edit->setEnabled(false);
        return;
    }

    m_icon->setPixmap(APPLICATION->icons()->getIcon(instance->iconKey()).pixmap(96, 96));
    m_title->setText(instance->name());
    m_subtitle->setText(instance->getStatusbarDescription());

    QStringList details;
    auto mcInstance = dynamic_cast<MinecraftInstance*>(instance);
    if (mcInstance && mcInstance->getPackProfile())
    {
        auto profile = mcInstance->getPackProfile();
        auto mc = profile->getComponent("net.minecraft");
        if (mc)
        {
            // La version exacte est plus utile que le seul nom du composant.
            QString mcVersion = mc->getVersion();
            if (mcVersion.isEmpty())
            {
                details << mc->getName();
            }
            else
            {
                details << QStringLiteral("%1 %2").arg(mc->getName(), mcVersion);
            }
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
            details << names.join(" + ");
        }
    }
    if (details.isEmpty())
    {
        details << instance->instanceRoot();
    }
    m_details->setText(details.join("   •   "));

    m_play->setText(tr("Lancer"));
    m_edit->setText(tr("Modifier l'instance"));
    m_play->setEnabled(true);
    m_edit->setEnabled(true);
}