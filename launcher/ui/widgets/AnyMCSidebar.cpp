#include "AnyMCSidebar.h"

#include <QAbstractButton>
#include <QFile>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "tasks/TaskFeedbackModel.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/TaskIndicator.h"

AnyMCSidebar::AnyMCSidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("anymcSidebar"));
    setFixedWidth(236);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setAttribute(Qt::WA_StyledBackground, true);

    // The sidebar owns its stylesheet so the rules always reach the widget,
    // whatever the application-wide sheet does.
    QFile styleFile(":/themes/anymc_sidebar.qss");
    if (styleFile.open(QFile::ReadOnly | QFile::Text))
    {
        setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }
    else
    {
        qWarning() << "AnyMC: feuille de style de la sidebar introuvable.";
    }

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    m_logo = new QLabel(this);
    m_logo->setObjectName(QStringLiteral("anymcSidebarLogo"));
    m_logo->setAlignment(Qt::AlignCenter);
    auto pixmap = APPLICATION->getThemedIcon("logo").pixmap(96, 96);
    if (!pixmap.isNull())
        m_logo->setPixmap(pixmap);
    layout->addWidget(m_logo);

    auto title = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, this);
    title->setObjectName(QStringLiteral("anymcSidebarTitle"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    // Les entrees sont de vrais boutons empiles : aucune ne peut etre masquee.
    m_entries = new QVBoxLayout();
    m_entries->setContentsMargins(0, 0, 0, 0);
    m_entries->setSpacing(4);
    layout->addLayout(m_entries, 1);

    // Pastille de selection glissante (spec 4.1 : etat actif anime). Elle
    // est placee derriere les boutons : seul son bord gauche depasse.
    // WA_StyledBackground obligatoire : sans lui, QWidget simple ignore le
    // fond decrit par la feuille (meme piege que la sidebar).
    m_indicator = new QWidget(this);
    m_indicator->setObjectName(QStringLiteral("anymcSidebarIndicator"));
    m_indicator->setAttribute(Qt::WA_StyledBackground, true);
    m_indicator->lower();

    addEntry(Home, "Accueil", "launcher");
    addEntry(Instances, "Instances", "viewfolder");
    addEntry(Discover, "Découvrir", "news");
    addEntry(Accounts, "Comptes", "accounts");
    addEntry(Settings, "Paramètres", "settings");

    m_version = new QLabel(BuildConfig.printableVersionString(), this);
    m_version->setObjectName(QStringLiteral("anymcSidebarVersion"));
    m_version->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_version);

    // Position initiale de la pastille : les boutons n ont pas encore de
    // geometrie tant que le layout n a pas tourne. Deux tentatives (0 ms
    // puis 250 ms) couvrent le premier affichage sans boucle infinie.
    QTimer::singleShot(0, this, [this]() { updateIndicator(false); });
    QTimer::singleShot(250, this, [this]() { updateIndicator(false); });
}

void AnyMCSidebar::setTaskModel(TaskFeedbackModel* model)
{
    // Bouton hors navigation (aucune section) : il ouvre un popover, la
    // page Telechargements n existe plus (Jalon 2).
    auto* indicator = new TaskIndicator(model, this);
    auto* mainLayout = qobject_cast<QVBoxLayout*>(layout());
    if (mainLayout)
    {
        // Juste au dessus de la version, en pied de sidebar.
        mainLayout->insertWidget(mainLayout->indexOf(m_version), indicator);
    }
}

void AnyMCSidebar::addEntry(Section section, const char* text, const QString& iconName)
{
    auto button = new QPushButton(tr(text), this);
    button->setObjectName(QStringLiteral("anymcSidebarEntry"));
    button->setCheckable(true);
    button->setAutoExclusive(false);
    button->setIcon(APPLICATION->getThemedIcon(iconName));
    button->setCursor(Qt::PointingHandCursor);
    button->setProperty("section", int(section));
    connect(button, &QPushButton::clicked, this, [this, section]() {
        setCurrentSection(section);
        emit sectionSelected(section);
    });
    m_entries->addWidget(button);
    m_buttons.append(button);
    if (section == Home)
    {
        button->setChecked(true);
    }
}

void AnyMCSidebar::setCurrentSection(Section section)
{
    m_current = section;
    for (auto* button : m_buttons)
    {
        button->setChecked(button->property("section").toInt() == int(section));
    }
    updateIndicator(true);
}

void AnyMCSidebar::updateIndicator(bool animate)
{
    QAbstractButton* active = nullptr;
    for (auto* button : m_buttons)
    {
        if (button->property("section").toInt() == int(m_current))
        {
            active = button;
            break;
        }
    }
    // Pas de bouton actif, ou layout pas encore tourne (geometrie vide) :
    // on ne peint rien plutot qu une pastille de taille invalide.
    if (!active || active->height() <= 0)
    {
        m_indicator->hide();
        return;
    }

    // Pastille fine sur le bord gauche de la rangee active : le texte du
    // bouton reste entierement lisible. Coordonnees dans la sidebar via
    // mapTo (le bouton vit dans m_entries, pas en enfant direct).
    const QPoint topLeft = active->mapTo(this, QPoint(0, 0));
    const QRect target(topLeft.x() - 8, topLeft.y() + 8, 3, active->height() - 16);
    if (target.height() <= 0)
    {
        m_indicator->hide();
        return;
    }

    if (!m_indicator->isVisible())
    {
        m_indicator->setGeometry(target);
        m_indicator->show();
        m_indicator->raise();
        return;
    }

    const QRect from = m_indicator->geometry();
    if (from == target)
    {
        return;
    }
    // Etat actif anime (spec 2.7 : 180 ms outCubic) ; reduced-motion =
    // deplacement immediat.
    if (animate && AnyMCStyle::animationsEnabled())
    {
        auto* animation = new QPropertyAnimation(m_indicator, "geometry", m_indicator);
        animation->setDuration(180);
        animation->setStartValue(from);
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        animation->start(QPropertyAnimation::DeleteWhenStopped);
    }
    else
    {
        m_indicator->setGeometry(target);
    }
}