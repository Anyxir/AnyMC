#include "PackCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "ui/widgets/AnimatedButton.h"

PackCard::PackCard(const AnyMCPack& pack, QWidget* parent) : QWidget(parent), m_pack(pack)
{
    setObjectName(QStringLiteral("packCard"));
    setAttribute(Qt::WA_StyledBackground, true);
    QFile styleFile(":/themes/anymc_packcard.qss");
    if (styleFile.open(QFile::ReadOnly | QFile::Text))
    {
        setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }

    auto root = new QHBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(16);

    auto column = new QVBoxLayout();
    column->setSpacing(4);

    m_title = new QLabel(this);
    m_title->setObjectName(QStringLiteral("packCardTitle"));
    m_title->setText(QString("%1  •  v%2").arg(m_pack.name, m_pack.version));
    column->addWidget(m_title);

    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName(QStringLiteral("packCardSubtitle"));
    m_subtitle->setText(QString("Minecraft %1  •  %2  •  %3").arg(m_pack.minecraftVersion, m_pack.loader, m_pack.packageType));
    column->addWidget(m_subtitle);

    m_details = new QLabel(this);
    m_details->setObjectName(QStringLiteral("packCardDetails"));
    m_details->setWordWrap(true);
    QStringList lines;
    if (!m_pack.description.isEmpty())
    {
        lines << m_pack.description;
    }
    lines << tr("Taille : %1 Mo   •   SHA-256 verifie apres telechargement").arg(qint64(m_pack.sizeBytes / (1024 * 1024)));
    if (!m_pack.loaderVersion.isEmpty())
    {
        lines << tr("Loader : %1").arg(m_pack.loaderVersion);
    }
    m_details->setText(lines.join("\n"));
    column->addWidget(m_details);

    root->addLayout(column, 1);

    m_install = new AnimatedButton(this);
    m_install->setObjectName(QStringLiteral("packCardInstall"));
    m_install->setText(tr("Ajouter l'instance"));
    connect(m_install, &QPushButton::clicked, this, [this]() { emit installRequested(m_pack); });
    root->addWidget(m_install, 0, Qt::AlignVCenter);
}

void PackCard::setBusy(bool busy)
{
    m_install->setEnabled(!busy);
    m_install->setText(busy ? tr("Installation...") : tr("Ajouter l'instance"));
}