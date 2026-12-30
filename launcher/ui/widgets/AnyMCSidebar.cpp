#include "AnyMCSidebar.h"

#include <QEvent>
#include <QFile>
#include <QLabel>
#include <QPainter>
#include <QPropertyAnimation>
#include <QToolButton>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "tasks/TaskFeedbackModel.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/TaskIndicator.h"

namespace
{
constexpr int kRailWidth = 76;
constexpr int kEntryWidth = 64;
constexpr int kEntryHeight = 56;
constexpr int kIconSize = 22;

/*! Icone claire au repos, doree quand le bouton est coche. */
QIcon railIcon(const QString& name)
{
    const QIcon source = APPLICATION->getThemedIcon(name);
    // Dessinee au double : nette aussi sur un ecran agrandi.
    const QPixmap rest = source.pixmap(QSize(kIconSize, kIconSize) * 2, 1.0);
    QPixmap active = rest;
    QPainter painter(&active);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(active.rect(), QColor(0xf0, 0xd5, 0x8e));
    painter.end();
    QIcon icon;
    icon.addPixmap(rest, QIcon::Normal, QIcon::Off);
    icon.addPixmap(active, QIcon::Normal, QIcon::On);
    return icon;
}
}  // namespace

AnyMCSidebar::AnyMCSidebar(QWidget* parent) : GlassPanel(26, parent)
{
    setObjectName(QStringLiteral("anymcSidebar"));
    setFixedWidth(kRailWidth + 2 * kShadow);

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

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(kShadow, kShadow + 14, kShadow, kShadow + 14);
    m_layout->setSpacing(4);

    auto* logo = new QLabel(this);
    logo->setObjectName(QStringLiteral("anymcSidebarLogo"));
    logo->setFixedSize(40, 40);
    logo->setToolTip(BuildConfig.LAUNCHER_DISPLAYNAME + QLatin1Char(' ') +
                     BuildConfig.printableVersionString());
    logo->setPixmap(QIcon(":/icons/anymc/scalable/logo-or.svg").pixmap(
        QSize(40, 40), devicePixelRatioF()));
    m_layout->addWidget(logo, 0, Qt::AlignHCenter);
    m_layout->addSpacing(10);

    // La pastille glisse derriere les boutons, qui sont transparents.
    m_indicator = new QWidget(this);
    m_indicator->setObjectName(QStringLiteral("anymcSidebarIndicator"));
    m_indicator->setAttribute(Qt::WA_StyledBackground, true);
    m_indicator->lower();

    addEntry(Home, tr("Jouer"), "play");
    addEntry(Discover, tr("Découvrir"), "decouvrir");
    addEntry(Skins, tr("Skins"), "skins");
    m_layout->addStretch(1);
    addEntry(Settings, tr("Réglages"), "parametres");
}

void AnyMCSidebar::setTaskModel(TaskFeedbackModel* model)
{
    auto* indicator = new TaskIndicator(model, this);
    indicator->setFixedSize(kEntryWidth, kEntryHeight);
    // Juste au-dessus des reglages, visible quand une tache tourne.
    m_layout->insertWidget(m_layout->indexOf(m_buttons.last()), indicator, 0,
                           Qt::AlignHCenter);
    auto sync = [model, indicator]() {
        bool running = false;
        for (int i = 0; i < model->count() && !running; ++i)
        {
            running =
                model->entryAt(i).state == TaskFeedbackModel::State::Running;
        }
        indicator->setVisible(running);
    };
    connect(model, &TaskFeedbackModel::changed, indicator, sync);
    sync();
}

void AnyMCSidebar::setAccountButton(QWidget* button)
{
    m_layout->addSpacing(6);
    m_layout->addWidget(button, 0, Qt::AlignHCenter);
}

void AnyMCSidebar::addEntry(Section section, const QString& text,
                            const QString& iconName)
{
    auto* button = new QToolButton(this);
    button->setObjectName(QStringLiteral("anymcSidebarEntry"));
    button->setText(text);
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setCheckable(true);
    button->setFocusPolicy(Qt::TabFocus);
    button->setIcon(railIcon(iconName));
    button->setIconSize(QSize(kIconSize, kIconSize));
    button->setFixedSize(kEntryWidth, kEntryHeight);
    button->installEventFilter(this);
    button->setCursor(Qt::PointingHandCursor);
    button->setProperty("section", int(section));
    connect(button, &QToolButton::clicked, this, [this, section]() {
        setCurrentSection(section);
        emit sectionSelected(section);
    });
    m_layout->addWidget(button, 0, Qt::AlignHCenter);
    m_buttons.append(button);
}

bool AnyMCSidebar::eventFilter(QObject* watched, QEvent* event)
{
    if ((event->type() == QEvent::Move || event->type() == QEvent::Resize) &&
        watched->property("section").toInt() == int(m_current))
    {
        updateIndicator(false);
    }
    return GlassPanel::eventFilter(watched, event);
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
    if (!active)
    {
        m_indicator->hide();
        return;
    }

    const QRect target = active->geometry();
    if (m_indicator->isVisible() && animate &&
        m_indicator->geometry() != target && AnyMCStyle::animationsEnabled())
    {
        // Etat actif anime (spec 2.7 : 180 ms outCubic).
        auto* animation =
            new QPropertyAnimation(m_indicator, "geometry", m_indicator);
        animation->setDuration(180);
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        animation->start(QPropertyAnimation::DeleteWhenStopped);
        return;
    }
    m_indicator->setGeometry(target);
    m_indicator->show();
}

#include "moc_AnyMCSidebar.cpp"
