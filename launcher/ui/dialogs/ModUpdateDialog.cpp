#include "ModUpdateDialog.h"
#include "CustomMessageBox.h"
#include "ProgressDialog.h"
#include "ScrollMessageBox.h"
#include "ui_ReviewMessageBox.h"

#include "tasks/ConcurrentTask.h"
#include "tasks/SequentialTask.h"
#include "tasks/Task.h"

#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/Mod.h"
#include "minecraft/mod/ModDetails.h"

#include "modplatform/EnsureMetadataTask.h"
#include "modplatform/ResolveDependenciesTask.h"
#include "modplatform/flame/FlameCheckUpdate.h"
#include "modplatform/modrinth/ModrinthCheckUpdate.h"

#include "Markdown.h"
#include "Version.h"
#include "ui/widgets/RemoteTextBrowser.h"

#include <QDebug>
#include <QFontMetrics>
#include <QMap>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBrowser>
#include <QTreeWidgetItem>
#include <list>
#include <utility>

static ModPlatform::ProviderCapabilities UpdateDialogProviderCaps;

static std::list<Version> mcVersions(BaseInstance* inst)
{
    return {static_cast<MinecraftInstance*>(inst)
                ->getPackProfile()
                ->getComponent("net.minecraft")
                ->getVersion()};
}

static ModAPI::ModLoaderTypes mcLoaders(BaseInstance* inst)
{
    return {static_cast<MinecraftInstance*>(inst)
                ->getPackProfile()
                ->getModLoaders()};
}

ModUpdateDialog::ModUpdateDialog(QWidget* parent, ModAPI::ResourceType type,
                                 BaseInstance* instance,
                                 const std::shared_ptr<ModFolderModel> mods,
                                 QList<Mod*>& search_for, bool update_mods)
    : ReviewMessageBox(parent, "", ""),
      m_parent(parent),
      m_mod_model(mods),
      m_candidates(search_for),
      m_second_try_metadata(new ConcurrentTask()),
      m_type(type),
      m_instance(instance),
      m_update_mods(update_mods)
{
    ReviewMessageBox::setGeometry(0, 0, 800, 600);

    setWindowTitle(tr("Mises à jour disponibles"));

    ui->explainLabel->setText(
        tr("Ces éléments vont être mis à jour :"));
    ui->onlyCheckedLabel->setText(
        tr("Seuls les éléments cochés seront mis à jour."));
}

void ModUpdateDialog::checkCandidates()
{
    // Ensure mods have valid metadata
    auto went_well = ensureMetadata();
    if (!went_well)
    {
        m_aborted = true;
        return;
    }

    do
    {
        // Report failed metadata generation
        if (!m_failed_metadata.empty())
        {
            QString text;
            for (const auto& failed : std::as_const(m_failed_metadata))
            {
                const auto& mod = std::get<0>(failed);
                const auto& reason = std::get<1>(failed);
                text +=
                    tr("<b>%1</b><br>%2<br>%3<br><br>")
                        .arg(mod->name(), mod->fileinfo().fileName(), reason);
            }

            ScrollMessageBox message_dialog(
                m_parent, tr("Mods introuvables en ligne"),
                tr("Ces mods ne peuvent pas être mis à jour automatiquement.<br>"
                   "Continuer avec les autres ?"),
                text);
            message_dialog.setModal(true);
            if (message_dialog.exec() == QDialog::Rejected)
            {
                m_aborted = true;
                break;
            }
        }

        auto versions = mcVersions(m_instance);
        auto loaders = mcLoaders(m_instance);

        SequentialTask check_task(m_parent, tr("Checking for updates"));

        if (!m_modrinth_to_update.empty())
        {
            m_modrinth_check_task = new ModrinthCheckUpdate(
                m_modrinth_to_update, versions, loaders, m_mod_model);
            connect(m_modrinth_check_task, &CheckUpdateTask::checkFailed, this,
                    &ModUpdateDialog::onCheckFailed);
            check_task.addTask(m_modrinth_check_task);
        }

        if (!m_flame_to_update.empty())
        {
            m_flame_check_task = new FlameCheckUpdate(
                m_flame_to_update, versions, loaders, m_mod_model);
            connect(m_flame_check_task, &CheckUpdateTask::checkFailed, this,
                    &ModUpdateDialog::onCheckFailed);
            check_task.addTask(m_flame_check_task);
        }

        connect(&check_task, &Task::failed, this,
                &ModUpdateDialog::onCheckTaskFailed);

        // Check for updates
        ProgressDialog progress_dialog(m_parent);
        progress_dialog.setSkipButton(true, tr("Abort"));
        progress_dialog.setWindowTitle(tr("Recherche des mises à jour…"));
        auto ret = progress_dialog.execWithTask(&check_task);

        if (check_task.wasSuccessful())
        {
            QStringList warnings = check_task.warnings();
            if (warnings.count())
            {
                CustomMessageBox::selectable(this, tr("Warnings"),
                                             warnings.join('\n'),
                                             QMessageBox::Warning)
                    ->exec();
            }
        }

        // If the dialog was skipped / some download error happened
        if (ret == QDialog::DialogCode::Rejected)
        {
            m_aborted = true;
            break;
        }

        // Add found updates for Modrinth
        if (m_modrinth_check_task)
        {
            auto modrinth_updates = m_modrinth_check_task->getUpdatable();
            for (auto& updatable : modrinth_updates)
            {
                qDebug() << QString("Mod %1 has an update available!")
                                .arg(updatable.name);

                appendMod(updatable);
                m_tasks.insert(updatable.name, updatable.download);
            }
        }

        // Add found updated for Flame
        if (m_flame_check_task)
        {
            auto flame_updates = m_flame_check_task->getUpdatable();
            for (auto& updatable : flame_updates)
            {
                qDebug() << QString("Mod %1 has an update available!")
                                .arg(updatable.name);

                appendMod(updatable);
                m_tasks.insert(updatable.name, updatable.download);
            }
        }

        // Updated mods may need mods that aren't installed yet
        if (!resolveUpdateDependencies())
        {
            m_aborted = true;
            break;
        }

        // Report failed update checking
        if (!m_failed_check_update.empty())
        {
            QString text;
            for (const auto& failed : std::as_const(m_failed_check_update))
            {
                const auto& mod = std::get<0>(failed);
                const auto& reason = std::get<1>(failed);
                const auto& recover_url = std::get<2>(failed);

                qDebug() << mod->name() << " failed to check for updates!";

                text += "<b>" + mod->name() + "</b>" + "<br>";
                if (!reason.isEmpty())
                {
                    text += reason + "<br>";
                }
                if (!recover_url.isEmpty())
                {
                    //: %1 is the link to download it manually
                    text += tr("Possible solution: Getting the latest version "
                               "manually:<br>%1<br>")
                                .arg(QString("<a href='%1'>%1</a>")
                                         .arg(recover_url.toString()));
                }
                text += "<br>";
            }

            ScrollMessageBox message_dialog(
                m_parent, tr("Mises à jour non vérifiées"),
                tr("Pas de mise à jour possible pour ces mods.<br>"
                   "Continuer avec les autres ?"),
                text);
            message_dialog.setModal(true);
            if (message_dialog.exec() == QDialog::Rejected)
            {
                m_aborted = true;
                break;
            }
        }

        // If there's no mod to be updated
        if (ui->modTreeWidget->topLevelItemCount() == 0)
        {
            m_no_updates = true;
        }
        else
        {
            // FIXME: Find a more efficient way of doing this!

            // Sort major items in alphabetical order (also sorts the children
            // unfortunately)
            ui->modTreeWidget->sortItems(0, Qt::SortOrder::AscendingOrder);

            // Re-sort the children
            auto* item = ui->modTreeWidget->topLevelItem(0);
            for (int i = 1; item != nullptr; ++i)
            {
                item->sortChildren(0, Qt::SortOrder::DescendingOrder);
                item = ui->modTreeWidget->topLevelItem(i);
            }
        }
    } while (0);

    if (m_aborted || m_no_updates)
    {
        QMetaObject::invokeMethod(this, "reject", Qt::QueuedConnection);
    }
}

void ModUpdateDialog::onCheckFailed(Mod* mod, QString reason, QUrl recovery)
{
    m_failed_check_update.append({mod, reason, recovery});
}

void ModUpdateDialog::onCheckTaskFailed(QString reason)
{
    CustomMessageBox::selectable(this, tr("Error"), reason,
                                 QMessageBox::Critical)
        ->exec();
}

// Part 1: Ensure we have a valid metadata
bool ModUpdateDialog::ensureMetadata()
{
    auto index_dir = indexDir();

    SequentialTask seq(m_parent, tr("Looking for metadata"));

    m_fallback_provider.clear();
    QList<Mod*> missing;

    for (auto candidate : std::as_const(m_candidates))
    {
        if (candidate->status() != ModStatus::NoMetadata)
        {
            onMetadataEnsured(candidate);
            continue;
        }

        // Sans fiche : Modrinth d abord, CurseForge pour ceux qui n y sont pas.
        missing.append(candidate);
        m_fallback_provider.insert(candidate->internal_id(),
                                   ModPlatform::Provider::FLAME);
    }

    if (!missing.isEmpty())
    {
        auto* task = new EnsureMetadataTask(missing, index_dir,
                                            ModPlatform::Provider::MODRINTH);
        connect(task, &EnsureMetadataTask::metadataReady, this,
                &ModUpdateDialog::onMetadataEnsured);
        connect(task, &EnsureMetadataTask::metadataFailed, this,
                &ModUpdateDialog::onFirstMetadataFailed);

        if (task->getHashingTask())
        {
            seq.addTask(task->getHashingTask());
        }

        seq.addTask(task);
    }

    seq.addTask(m_second_try_metadata);

    ProgressDialog checking_dialog(m_parent);
    checking_dialog.setSkipButton(true, tr("Abort"));
    checking_dialog.setWindowTitle(tr("Identification des mods…"));
    auto ret_metadata = checking_dialog.execWithTask(&seq);

    return (ret_metadata != QDialog::DialogCode::Rejected);
}

void ModUpdateDialog::onMetadataEnsured(Mod* mod)
{
    // When the mod is a folder, for instance
    if (!mod->metadata() || !m_update_mods)
    {
        return;
    }

    switch (mod->metadata()->provider)
    {
        case ModPlatform::Provider::MODRINTH:
            m_modrinth_to_update.push_back(mod);
            break;
        case ModPlatform::Provider::FLAME:
            m_flame_to_update.push_back(mod);
            break;
    }
}

void ModUpdateDialog::onFirstMetadataFailed(Mod* mod)
{
    auto it = m_fallback_provider.constFind(mod->internal_id());
    if (it == m_fallback_provider.cend())
    {
        onMetadataFailed(mod);
        return;
    }

    auto* task = new EnsureMetadataTask(mod, indexDir(), *it);
    connect(task, &EnsureMetadataTask::metadataReady, this,
            &ModUpdateDialog::onMetadataEnsured);
    connect(task, &EnsureMetadataTask::metadataFailed, this,
            &ModUpdateDialog::onMetadataFailed);

    m_second_try_metadata->addTask(task);
}

void ModUpdateDialog::onMetadataFailed(Mod* mod)
{
    QString reason{
        tr("Absent de Modrinth et de CurseForge.")};

    m_failed_metadata.append({mod, reason});
}

void ModUpdateDialog::appendMod(CheckUpdateTask::UpdatableMod const& info)
{
    auto item_top = new QTreeWidgetItem(ui->modTreeWidget);
    item_top->setCheckState(0, Qt::CheckState::Checked);
    item_top->setText(0, info.name);
    item_top->setExpanded(true);

    auto provider_item = new QTreeWidgetItem(item_top);
    provider_item->setText(
        0, tr("Source : %1")
               .arg(info.source_name.isEmpty()
                        ? UpdateDialogProviderCaps.readableName(info.provider)
                        : info.source_name));

    if (!info.required_by.isEmpty())
    {
        auto required_by_item = new QTreeWidgetItem(item_top);
        required_by_item->setText(0,
                                  tr("Demandé par : %1").arg(info.required_by));
    }

    auto old_version_item = new QTreeWidgetItem(item_top);
    old_version_item->setText(
        0, tr("Version actuelle : %1")
               .arg(info.old_version.isEmpty() ? tr("pas installé")
                                               : info.old_version));

    auto new_version_item = new QTreeWidgetItem(item_top);
    new_version_item->setText(0, tr("Nouvelle version : %1").arg(info.new_version));

    // New dependencies may not come with one
    if (!info.changelog.isEmpty())
    {
        auto changelog_item = new QTreeWidgetItem(item_top);
        changelog_item->setText(0, tr("Nouveautés"));

        auto changelog = new QTreeWidgetItem(changelog_item);
        auto changelog_area = new RemoteTextBrowser();

        switch (info.provider)
        {
            case ModPlatform::Provider::MODRINTH:
                changelog_area->setHtml(
                    Markdown::toHtml(info.changelog.toUtf8()));
                break;
            case ModPlatform::Provider::FLAME:
                changelog_area->setHtml(Markdown::lowerHtml(info.changelog));
                break;
        }

        changelog_area->setLineWrapMode(QTextBrowser::LineWrapMode::NoWrap);
        changelog_area->setVerticalScrollBarPolicy(
            Qt::ScrollBarPolicy::ScrollBarAsNeeded);

        // HACK: Is there a better way of achieving this?
        auto font_height = QFontMetrics(changelog_area->font()).height();
        changelog_area->setMaximumHeight((changelog_area->toPlainText().count(
                                              QRegularExpression("\n|<br>")) +
                                          2) *
                                         font_height);

        ui->modTreeWidget->setItemWidget(changelog, 0, changelog_area);
    }

    ui->modTreeWidget->addTopLevelItem(item_top);
}

bool ModUpdateDialog::resolveUpdateDependencies()
{
    QList<ResolveDependenciesTask::Selected> selected;
    for (auto* task : std::as_const(m_tasks))
    {
        selected.append({task->getPack(), task->getVersion()});
    }
    if (selected.isEmpty())
    {
        return true;
    }

    ResolveDependenciesTask task(selected, m_instance, m_mod_model->allMods());
    ProgressDialog progress_dialog(m_parent);
    progress_dialog.setSkipButton(true, tr("Skip"));
    progress_dialog.execWithTask(&task);

    for (const auto& dependency : task.resolved())
    {
        if (m_tasks.contains(dependency.pack.name))
        {
            continue;
        }

        auto* download = new ModDownloadTask(dependency.pack,
                                             dependency.version, m_mod_model);
        auto version = dependency.version.version_number.isEmpty()
                           ? dependency.version.version
                           : dependency.version.version_number;
        CheckUpdateTask::UpdatableMod info(
            dependency.pack.name, {}, {}, version, dependency.version.changelog,
            dependency.pack.provider, download);
        info.required_by = dependency.required_by;
        if (!dependency.pack.apiUrl.isEmpty())
        {
            auto source = Modrinth::findSource(dependency.pack.apiUrl);
            info.source_name =
                source ? source->displayName() : dependency.pack.apiUrl;
        }

        appendMod(info);
        m_tasks.insert(dependency.pack.name, download);
    }

    if (task.unresolved().isEmpty())
    {
        return true;
    }

    ScrollMessageBox message_dialog(
        m_parent, tr("Dépendances manquantes"),
        tr("Ces mods sont demandés par les mises à jour, mais n'ont pas pu "
           "être trouvés.<br>Continuer quand même ?"),
        task.unresolvedText());
    message_dialog.setModal(true);
    return message_dialog.exec() != QDialog::Rejected;
}

const QList<ModDownloadTask*> ModUpdateDialog::getTasks()
{
    QList<ModDownloadTask*> list;

    auto* item = ui->modTreeWidget->topLevelItem(0);

    for (int i = 1; item != nullptr; ++i)
    {
        if (item->checkState(0) == Qt::CheckState::Checked)
        {
            if (auto* task = m_tasks.take(item->text(0)))
            {
                list.push_back(task);
            }
        }

        item = ui->modTreeWidget->topLevelItem(i);
    }

    return list;
}

#include "moc_ModUpdateDialog.cpp"
