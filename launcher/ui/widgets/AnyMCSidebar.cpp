#include "AnyMCSidebar.h"

#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"

AnyMCSidebar::AnyMCSidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("anymcSidebar"));
    setFixedWidth(236);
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

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("anymcSidebarList"));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setIconSize(QSize(20, 20));
    m_list->setUniformItemSizes(true);
    m_list->setSpacing(2);

    addEntry(Home, "Accueil", "launcher");
    addEntry(Instances, "Instances", "viewfolder");
    addEntry(Discover, "Decouvrir", "news");
    addEntry(Downloads, "Telechargements", "storage");
    addEntry(Accounts, "Comptes", "accounts");
    addEntry(Settings, "Parametres", "settings");

    layout->addWidget(m_list, 1);

    m_version = new QLabel(BuildConfig.printableVersionString(), this);
    m_version->setObjectName(QStringLiteral("anymcSidebarVersion"));
    m_version->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_version);

    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        auto item = m_list->item(row);
        emit sectionSelected(Section(item->data(Qt::UserRole).toInt()));
    });
}

void AnyMCSidebar::addEntry(Section section, const char* text, const QString& iconName)
{
    auto item = new QListWidgetItem(tr(text));
    item->setData(Qt::UserRole, int(section));
    item->setIcon(APPLICATION->getThemedIcon(iconName));
    item->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    m_list->addItem(item);
}

void AnyMCSidebar::setCurrentSection(Section section)
{
    for (int i = 0; i < m_list->count(); ++i)
    {
        if (m_list->item(i)->data(Qt::UserRole).toInt() == int(section))
        {
            m_list->setCurrentRow(i);
            return;
        }
    }
}