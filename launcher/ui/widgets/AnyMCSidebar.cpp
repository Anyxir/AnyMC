#include "AnyMCSidebar.h"

#include <QAbstractButton>
#include <QFile>
#include <QHBoxLayout>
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
    layout->setContentsMargins(12, 20, 12, 12);
    layout->setSpacing(8);

    m_logo = new QLabel(this);
    m_logo->setObjectName(QStringLiteral("anymcSidebarLogo"));
    m_logo->setAlignment(Qt::AlignCenter);
    m_logo->setFixedSize(36, 36);
    auto pixmap = APPLICATION->getThemedIcon("logo").pixmap(QSize(36, 36), devicePixelRatioF());
    if (!pixmap.isNull())
        m_logo->setPixmap(pixmap);
    // Marque compacte sur une ligne : la navigation commence en haut.
    auto brand = new QHBoxLayout();
    brand->setContentsMargins(6, 0, 0, 12);
    brand->setSpacing(10);
    brand->addWidget(m_logo);

    auto title = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, this);
    title->setObjectName(QStringLiteral("anymcSidebarTitle"));
    title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    brand->addWidget(title, 1);
    layout->addLayout(brand);

    // Les entrees sont de vrais boutons empiles : aucune ne peut etre masquee.
    m_entries = new QVBoxLayout();
    m_entries->setContentsMargins(0, 0, 0, 0);
    m_entries->setSpacing(4);
    layout->addLayout(m_entries);
    layout->addStretch(1);

    // Pastille de selection glissante (spec 4.1 : etat actif anime). Elle
    // est placee derriere les boutons : seul son bord gauche depasse.
    // WA_StyledBackground obligatoire : sans lui, QWidget simple ignore le
    // fond decrit par la feuille (meme piege que la sidebar).
    m_indicator = new QWidget(this);
    m_indicator->setObjectName(QStringLiteral("anymcSidebarIndicator"));
    m_indicator->setAttribute(Qt::WA_StyledBackground, true);
    m_indicator->lower();

    addEntry(Home, "Accueil", "accueil");
    addEntry(Instances, "Instances", "instances");
    addEntry(Discover, "Découvrir", "decouvrir");
    addEntry(Accounts, "Comptes", "comptes");
    addEntry(Settings, "Paramètres", "parametres");

    m_version = new QLabel(BuildConfig.printableVersionString(), this);
    m_version->setObjectName(QStringLiteral("anymcSidebarVersion"));
    m_version->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_version);

    // La pastille suit la geometrie reelle des boutons (voir eventFilter) :
    // de simples temporisations la laissaient au mauvais endroit quand le
    // layout bougeait apres coup.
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
        // Spec 4.2 : visible uniquement si une tache est active (la barre
        // d etat porte deja l acces permanent).
        auto sync = [model, indicator]() {
            bool running = false;
            for (int i = 0; i < model->count() && !running; ++i)
            {
                running = model->entryAt(i).state == TaskFeedbackModel::State::Running;
            }
            indicator->setVisible(running);
        };
        connect(model, &TaskFeedbackModel::changed, indicator, sync);
        sync();
    }
}

void AnyMCSidebar::addEntry(Section section, const char* text, const QString& iconName)
{
    auto button = new QPushButton(tr(text), this);
    button->setObjectName(QStringLiteral("anymcSidebarEntry"));
    button->setCheckable(true);
    button->setAutoExclusive(false);
    button->setIcon(APPLICATION->getThemedIcon(iconName));
    button->setIconSize(QSize(20, 20));
    button->installEventFilter(this);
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

bool AnyMCSidebar::eventFilter(QObject* watched, QEvent* event)
{
    if ((event->type() == QEvent::Move || event->type() == QEvent::Resize) &&
        watched->property("section").toInt() == int(m_current))
    {
        updateIndicator(false);
    }
    return QWidget::eventFilter(watched, event);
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