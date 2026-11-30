#include "AnyMCSidebar.h"

#include <QAbstractButton>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"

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

    addEntry(Home, "Accueil", "launcher");
    addEntry(Instances, "Instances", "viewfolder");
    addEntry(Discover, "Decouvrir", "news");
    addEntry(Downloads, "Telechargements", "storage");
    addEntry(Accounts, "Comptes", "accounts");
    addEntry(Settings, "Parametres", "settings");

    m_version = new QLabel(BuildConfig.printableVersionString(), this);
    m_version->setObjectName(QStringLiteral("anymcSidebarVersion"));
    m_version->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_version);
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
    if (section == Instances)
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
}