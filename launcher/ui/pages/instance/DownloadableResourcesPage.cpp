// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PolyMC - Minecraft Launcher
 *  Copyright (c) 2026 crueter <crueter@crueter.xyz>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */
#include "DownloadableResourcesPage.h"
#include "FileSystem.h"
#include "Json.h"
#include "minecraft/mod/PackReferences.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "modplatform/modrinth/ModrinthFiles.h"
#include "modplatform/modrinth/ModrinthPackIndex.h"
#include "net/NetJob.h"
#include "net/Upload.h"
#include "ui/widgets/ContentList.h"
#include "ui_ExternalResourcesPage.h"
#include "Application.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "tasks/ConcurrentTask.h"
#include "tasks/Task.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ProgressDialog.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QSortFilterProxyModel>

DownloadableResourcesPage::DownloadableResourcesPage(
    BaseInstance* instance, std::shared_ptr<ResourceFolderModel> model,
    QWidget* parent)
    : ExternalResourcesPage(instance, model, parent)
{
}

bool DownloadableResourcesPage::runTasks(const QList<ModDownloadTask*>& toRun)
{
    ConcurrentTask tasks(this);
    for (auto* task : toRun)
    {
        tasks.addTask(task);
    }

    ProgressDialog loadDialog(this);
    loadDialog.setSkipButton(true, tr("Abort"));
    loadDialog.execWithTask(&tasks);

    if (tasks.wasSuccessful())
    {
        const auto warnings = tasks.warnings();
        if (warnings.count())
        {
            CustomMessageBox::selectable(
                this, tr("Warnings"), warnings.join('\n'), QMessageBox::Warning)
                ->show();
        }
    }
    else if (tasks.getState() == Task::State::AbortedByUser)
    {
        CustomMessageBox::selectable(this, tr("Aborted"),
                                     tr("Download stopped by user."),
                                     QMessageBox::Information)
            ->show();
    }
    else
    {
        CustomMessageBox::selectable(this, tr("Error"), tasks.failReason(),
                                     QMessageBox::Critical)
            ->show();
    }

    m_model->update();
    return tasks.wasSuccessful();
}

void DownloadableResourcesPage::setupPackUpdates(const QStringList& loaders)
{
    m_packUpdates = true;
    ui->actionsToolbar->insertActionAfter(ui->actionAddItem,
                                          ui->actionUpdateItem);
    m_header->addButton(ui->actionUpdateItem, QStringLiteral("actualiser"));
    ui->actionUpdateItem->setEnabled(m_controlsEnabled);
    connect(ui->actionUpdateItem, &QAction::triggered, this,
            [this, loaders]() { findUpdates(loaders); });
}

void DownloadableResourcesPage::runningStateChanged(bool running)
{
    ExternalResourcesPage::runningStateChanged(running);
    if (m_packUpdates)
    {
        ui->actionUpdateItem->setEnabled(!running);
    }
}

void DownloadableResourcesPage::updatesFailed()
{
    ui->actionUpdateItem->setEnabled(m_controlsEnabled);
    CustomMessageBox::selectable(
        this, tr("Mises à jour"),
        tr("Modrinth ne répond pas. Vérifie ta connexion, puis réessaie."),
        QMessageBox::Warning)
        ->exec();
}

void DownloadableResourcesPage::findUpdates(const QStringList& loaders)
{
    auto* instance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!m_controlsEnabled || !instance)
    {
        return;
    }
    QStringList files;
    const auto add = [&](int row) {
        const auto& pack = m_model->at(row);
        if (pack.enabled() && pack.fileinfo().isFile())
        {
            files.append(pack.fileinfo().absoluteFilePath());
        }
    };
    const auto rows = ui->treeView->selectionModel()->selectedRows();
    for (const auto& row : rows)
    {
        add(m_filterModel->mapToSource(row).row());
    }
    for (int row = 0; rows.isEmpty() && row < int(m_model->size()); ++row)
    {
        add(row);
    }

    ui->actionUpdateItem->setEnabled(false);
    const QString minecraft =
        instance->getPackProfile()->getComponentVersion("net.minecraft");
    ModrinthFiles::lookup(files, this, [=](bool ok, const auto& matches) {
        if (!ok)
        {
            updatesFailed();
            return;
        }
        QJsonArray hashes;
        for (const auto& match : matches)
        {
            if (!match.version.isEmpty())
            {
                hashes.append(match.sha1);
            }
        }
        if (hashes.isEmpty())
        {
            installUpdates({});
            return;
        }
        const QJsonObject body{
            { "hashes", hashes },
            { "algorithm", "sha1" },
            { "loaders", QJsonArray::fromStringList(loaders) },
            { "game_versions", QJsonArray{ minecraft } }
        };
        auto response = std::make_shared<QByteArray>();
        auto* job =
            new NetJob("Modrinth::PackUpdates", APPLICATION->network());
        job->addNetAction(Net::Upload::makeByteArray(
            ModrinthAPI().apiRoot() + "/version_files/update", response.get(),
            QJsonDocument(body).toJson()));
        // Le tampon vit aussi longtemps que le travail qui y ecrit.
        connect(job, &NetJob::finished, job,
                [job, response]() { job->deleteLater(); });
        connect(job, &NetJob::failed, this,
                &DownloadableResourcesPage::updatesFailed);
        connect(job, &NetJob::succeeded, this, [=]() {
            const auto latest = QJsonDocument::fromJson(*response).object();
            const auto published = [](const QJsonObject& version) {
                return QDateTime::fromString(
                    version["date_published"].toString(), Qt::ISODate);
            };
            QList<Update> updates;
            for (auto it = matches.cbegin(); it != matches.cend(); ++it)
            {
                auto version = latest[it->sha1].toObject();
                // La derniere version pour ce Minecraft peut etre plus
                // ancienne que celle qui est installee.
                if (it->version.isEmpty() || version.isEmpty() ||
                    published(version) <= published(it->version))
                {
                    continue;
                }
                Update update;
                update.oldName = QFileInfo(it.key()).fileName();
                try
                {
                    update.version = Modrinth::loadIndexedPackVersion(version);
                }
                catch (const JSONValidationError& error)
                {
                    qWarning() << "Skipped a pack update:" << error.cause();
                    continue;
                }
                update.pack.name = update.oldName;
                update.pack.addonId = update.version.addonId;
                updates.append(update);
            }
            installUpdates(updates);
        });
        job->start();
    });
}

void DownloadableResourcesPage::installUpdates(const QList<Update>& updates)
{
    ui->actionUpdateItem->setEnabled(m_controlsEnabled);
    if (updates.isEmpty())
    {
        CustomMessageBox::selectable(this, tr("Mises à jour"),
                                     tr("Tout est déjà à jour."),
                                     QMessageBox::Information)
            ->exec();
        return;
    }
    QStringList lines;
    QList<ModDownloadTask*> tasks;
    for (const auto& update : updates)
    {
        lines.append(tr("%1 → %2").arg(update.oldName,
                                       update.version.version_number));
    }
    if (CustomMessageBox::selectable(
            this, tr("Mises à jour"),
            tr("Mettre à jour ces packs ?\n\n%1").arg(lines.join('\n')),
            QMessageBox::Question, QMessageBox::Yes | QMessageBox::No,
            QMessageBox::Yes)
                ->exec() != QMessageBox::Yes ||
        !m_controlsEnabled)
    {
        return;
    }
    for (const auto& update : updates)
    {
        tasks.append(
            new ModDownloadTask(update.pack, update.version, m_model, false));
    }
    if (!runTasks(tasks))
    {
        return;
    }
    for (const auto& update : updates)
    {
        const QString& name = update.version.fileName;
        if (name.compare(update.oldName, Qt::CaseInsensitive) != 0 &&
            QFile::exists(m_model->dir().filePath(name)))
        {
            renamePackReferences(m_instance->gameRoot(), update.oldName, name);
            m_model->uninstallResource(update.oldName);
        }
    }
    m_model->update();
}

#include "moc_DownloadableResourcesPage.cpp"
