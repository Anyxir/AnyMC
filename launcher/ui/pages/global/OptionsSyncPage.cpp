#include "OptionsSyncPage.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "anypacks/OptionsSync.h"
#include "anypacks/OptionsSyncTask.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/dialogs/CustomMessageBox.h"

namespace
{
QString referenceFile()
{
    return FS::PathCombine(APPLICATION->root(), "anymc-packs", "options-reference.txt");
}

QString historyDir()
{
    return FS::PathCombine(APPLICATION->root(), "anymc-packs", "options-history");
}
}  // namespace

OptionsSyncPage::OptionsSyncPage(QWidget* parent) : QMainWindow(parent)
{
    setObjectName(QStringLiteral("anymcOptionsPage"));
    auto central = new QWidget(this);
    auto layout = new QVBoxLayout(central);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    m_status = new QLabel(central);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    auto buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    m_sync = new QPushButton(tr("Synchroniser maintenant"), central);
    connect(m_sync, &QPushButton::clicked, this, &OptionsSyncPage::syncNow);
    buttons->addWidget(m_sync);
    m_restore = new QPushButton(tr("Restaurer la version choisie"), central);
    connect(m_restore, &QPushButton::clicked, this, &OptionsSyncPage::restoreSelected);
    buttons->addWidget(m_restore);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    auto title = new QLabel(tr("Sauvegardes disponibles"), central);
    layout->addWidget(title);

    m_history = new QListWidget(central);
    layout->addWidget(m_history, 1);

    setCentralWidget(central);
    refresh();
}

QString OptionsSyncPage::displayName() const
{
    return tr("Synchronisation AnyMC");
}

QIcon OptionsSyncPage::icon() const
{
    return APPLICATION->getThemedIcon("settings");
}

QString OptionsSyncPage::helpPage() const
{
    return QString();
}

void OptionsSyncPage::retranslate()
{
    m_sync->setText(tr("Synchroniser maintenant"));
    m_restore->setText(tr("Restaurer la version choisie"));
    refresh();
}

void OptionsSyncPage::refresh()
{
    m_historyFiles.clear();
    m_history->clear();

    const QString reference = referenceFile();
    const QString history = historyDir();
    QStringList lines;

    if (QFileInfo::exists(reference))
    {
        bool ok = false;
        int version = 0;
        const auto entries = AnyMC::readOptions(reference, ok, version);
        lines << tr("Fichier de reference : %1 (%2 parametres, schema %3)")
                     .arg(reference)
                     .arg(entries.size())
                     .arg(version);
    }
    else
    {
        lines << tr("Aucun fichier de reference pour l'instant. Il sera cree a la premiere fermeture de jeu.");
    }

    const QDir dir(history);
    const auto entries = dir.entryList(QStringList() << "*.txt", QDir::Files, QDir::Name | QDir::Reversed);
    lines << tr("Sauvegardes : %1").arg(entries.size());
    m_status->setText(lines.join('\n'));

    for (const auto& name : entries)
    {
        auto item = new QListWidgetItem(name.left(name.length() - 4), m_history);
        item->setData(Qt::UserRole, dir.absoluteFilePath(name));
        m_history->addItem(item);
        m_historyFiles.append(dir.absoluteFilePath(name));
    }
    m_restore->setEnabled(!m_historyFiles.isEmpty());
}

void OptionsSyncPage::syncNow()
{
    auto instance = APPLICATION->instances()->getInstanceById(
        APPLICATION->settings()->get("SelectedInstance").toString());
    if (!instance)
    {
        CustomMessageBox::selectable(this, tr("Aucune instance"),
                                      tr("Selectionne d'abord une instance dans la page Accueil."),
                                      QMessageBox::Warning)->show();
        return;
    }
    auto task = new OptionsSyncTask(instance.get(), this);
    task->setReferenceFile(referenceFile());
    task->setHistoryDir(historyDir());
    connect(task, &Task::failed, this, [this](const QString& reason) {
        CustomMessageBox::selectable(this, tr("Synchronisation echouee"), reason, QMessageBox::Critical)->show();
    });
    connect(task, &Task::succeeded, this, [this]() { refresh(); });
    task->start();
}

void OptionsSyncPage::restoreSelected()
{
    const auto selected = m_history->currentItem();
    if (!selected)
    {
        return;
    }

    auto instance = APPLICATION->instances()->getInstanceById(
        APPLICATION->settings()->get("SelectedInstance").toString());
    if (!instance)
    {
        CustomMessageBox::selectable(this, tr("Aucune instance"),
                                      tr("Selectionne d'abord une instance dans la page Accueil."),
                                      QMessageBox::Warning)->show();
        return;
    }

    auto mcInstance = dynamic_cast<MinecraftInstance*>(instance.get());
    if (!mcInstance)
    {
        return;
    }
    const QString target = FS::PathCombine(mcInstance->gameRoot(), "options.txt");

    bool ok = false;
    int version = 0;
    const auto entries = AnyMC::readOptions(selected->data(Qt::UserRole).toString(), ok, version);
    if (!ok || !AnyMC::writeOptions(target, entries, version))
    {
        CustomMessageBox::selectable(this, tr("Restauration echouee"),
                                      tr("Impossible d'ecrire %1.").arg(target),
                                      QMessageBox::Critical)->show();
        return;
    }
    CustomMessageBox::selectable(this, tr("Restauration terminee"),
                                  tr("Les reglages de l'instance %1 ont ete remplaces par cette sauvegarde.").arg(instance->name()),
                                  QMessageBox::Information)->show();
    refresh();
}

#include "moc_OptionsSyncPage.cpp"