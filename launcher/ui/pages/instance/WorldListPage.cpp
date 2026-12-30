// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PolyMC - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "WorldListPage.h"
#include "ui/DesktopShortcut.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/WorldDataPacksDialog.h"
#include "ui/widgets/ContentList.h"
#include "ui/widgets/EmptyState.h"
#include "ui_WorldListPage.h"
#include "minecraft/WorldList.h"
#include "minecraft/World.h"
#include "minecraft/WorldBackup.h"
#include "minecraft/MinecraftInstance.h"

#include <QEvent>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <QMenu>
#include <QKeyEvent>
#include <QClipboard>
#include <QMessageBox>
#include <QTreeView>
#include <QInputDialog>
#include <QProcess>
#include <Qt>
#include <QDebug>
#include <QFileInfo>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QPersistentModelIndex>
#include <QSize>
#include <QSortFilterProxyModel>
#include <QVariant>

#include <cstdint>
#include <memory>
#include <utility>

#include "tools/MCEditTool.h"
#include "FileSystem.h"

#include "ui/GuiUtil.h"
#include "DesktopServices.h"

#include "Application.h"

class WorldListProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    WorldListProxyModel(QObject* parent) : QSortFilterProxyModel(parent)
    {
    }

    virtual QVariant data(const QModelIndex& index,
                          int role = Qt::DisplayRole) const
    {
        QModelIndex sourceIndex = mapToSource(index);

        if (index.column() == 0 && role == Qt::DecorationRole)
        {
            WorldList* worlds = qobject_cast<WorldList*>(sourceModel());
            auto iconFile =
                worlds->data(sourceIndex, WorldList::IconFileRole).toString();
            if (iconFile.isNull())
            {
                // NOTE: Minecraft uses the same placeholder for servers AND
                // worlds
                return APPLICATION->getThemedIcon("unknown_server");
            }
            return QIcon(iconFile);
        }

        return sourceIndex.data(role);
    }
};

WorldListPage::WorldListPage(BaseInstance* inst,
                             std::shared_ptr<WorldList> worlds, QWidget* parent)
    : QMainWindow(parent),
      m_inst(inst),
      ui(new Ui::WorldListPage),
      m_worlds(worlds)
{
    ui->setupUi(this);

    ui->toolBar->insertSpacer(ui->actionRefresh);

    WorldListProxyModel* proxy = new WorldListProxyModel(this);
    proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    proxy->setSourceModel(m_worlds.get());
    proxy->setSortRole(Qt::UserRole);
    ui->worldTreeView->setSortingEnabled(true);
    ui->worldTreeView->setModel(proxy);
    ui->worldTreeView->installEventFilter(this);
    ui->worldTreeView->setContextMenuPolicy(Qt::CustomContextMenu);
    ui->worldTreeView->setIconSize(QSize(64, 64));
    connect(ui->worldTreeView, &QTreeView::customContextMenuRequested, this,
            &WorldListPage::ShowContextMenu);

    ui->toolBar->hide();
    auto* header = new PageHeader(this);
    header->addButton(ui->actionAdd, QStringLiteral("plus"));
    connect(header, &PageHeader::menuRequested, this,
            [this](const QPoint& global) {
                ShowContextMenu(ui->worldTreeView->mapFromGlobal(global));
            });
    auto* empty = new EmptyState(this);
    empty->setIcon(APPLICATION->getThemedIcon("monde"));
    empty->setTitle(tr("Aucun monde"));
    empty->setSubtitle(tr("Crée ton premier monde dans le jeu, ou ajoute-en un "
                          "depuis un fichier zip."));
    ui->verticalLayout->insertWidget(0, header, 0, Qt::AlignRight);
    ui->verticalLayout->insertWidget(1, empty, 1, Qt::AlignCenter);

    auto* view = ui->worldTreeView;
    setupContentList(view, WorldList::NameColumn);
    view->header()->setSectionResizeMode(WorldList::NameColumn,
                                         QHeaderView::Stretch);
    view->sortByColumn(WorldList::LastPlayedColumn, Qt::DescendingOrder);
    showWhenEmpty(view, empty);
    auto* delegate = new PlayRowDelegate(
        [](const QModelIndex& index) {
            ContentRow row;
            row.title = index.data().toString();
            row.meta =
                index.siblingAtColumn(WorldList::GameModeColumn)
                    .data()
                    .toString() +
                QStringLiteral("  ·  ") +
                index.siblingAtColumn(WorldList::SizeColumn).data().toString();
            row.description =
                tr("Joué le %1")
                    .arg(QLocale().toString(
                        index.data(WorldList::LastPlayedRole).toDateTime(),
                        QLocale::ShortFormat));
            row.icon = index.data(Qt::DecorationRole)
                           .value<QIcon>()
                           .pixmap(QSize(64, 64));
            return row;
        },
        view);
    view->setItemDelegate(delegate);
    connect(delegate, &PlayRowDelegate::played, this,
            [this](const QModelIndex& index) {
                ui->worldTreeView->setCurrentIndex(index);
                on_actionJoin_triggered();
            });

    connect(ui->worldTreeView->selectionModel(),
            &QItemSelectionModel::currentChanged, this,
            &WorldListPage::worldChanged);
    worldChanged(QModelIndex(), QModelIndex());
}

void WorldListPage::openedImpl()
{
    m_worlds->startWatching();
}

void WorldListPage::closedImpl()
{
    m_worlds->stopWatching();
}

WorldListPage::~WorldListPage()
{
    m_worlds->stopWatching();
    delete ui;
}

void WorldListPage::ShowContextMenu(const QPoint& pos)
{
    auto menu = ui->toolBar->createContextMenu(this, tr("Context menu"));
    menu->exec(ui->worldTreeView->mapToGlobal(pos));
    delete menu;
}

QMenu* WorldListPage::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->toolBar->toggleViewAction());
    return filteredMenu;
}

bool WorldListPage::shouldDisplay() const
{
    return true;
}

void WorldListPage::retranslate()
{
    ui->retranslateUi(this);
}

bool WorldListPage::worldListFilter(QKeyEvent* keyEvent)
{
    switch (keyEvent->key())
    {
        case Qt::Key_Delete:
            on_actionRemove_triggered();
            return true;
        default:
            break;
    }
    return QWidget::eventFilter(ui->worldTreeView, keyEvent);
}

bool WorldListPage::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() != QEvent::KeyPress)
    {
        return QWidget::eventFilter(obj, ev);
    }
    QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
    if (obj == ui->worldTreeView)
    {
        return worldListFilter(keyEvent);
    }
    return QWidget::eventFilter(obj, ev);
}

void WorldListPage::on_actionRemove_triggered()
{
    auto proxiedIndex = getSelectedWorld();

    if (!proxiedIndex.isValid())
    {
        return;
    }

    // The world list can be reloaded while the question below is shown.
    // Remember which world was picked, so we never delete another one that
    // ended up in its row.
    QPersistentModelIndex worldIndex(proxiedIndex);

    auto result =
        CustomMessageBox::destructive(
            this, tr("Supprimer ce monde"),
            tr("Supprimer « %1 » ? Ce monde sera perdu pour toujours.")
                .arg(m_worlds->data(proxiedIndex, WorldList::NameRole)
                         .toString()),
            tr("Supprimer"))
            ->exec();
    if (result != QMessageBox::Yes)
    {
        return;
    }
    if (!worldIndex.isValid())
    {
        return;
    }
    m_worlds->stopWatching();
    m_worlds->deleteWorld(worldIndex.row());
    m_worlds->startWatching();
}

void WorldListPage::on_actionView_Folder_triggered()
{
    DesktopServices::openPath(m_worlds->dir().absolutePath(), true);
}

void WorldListPage::on_actionDatapacks_triggered()
{
    QModelIndex index = getSelectedWorld();

    if (!index.isValid())
    {
        return;
    }

    // datapacks are fine to edit while the world is open

    auto fullPath = m_worlds->data(index, WorldList::FolderRole).toString();
    auto worldName = m_worlds->data(index, WorldList::NameRole).toString();

    WorldDataPacksDialog dialog(static_cast<MinecraftInstance*>(m_inst),
                                worldName,
                                FS::PathCombine(fullPath, "datapacks"), this);

    dialog.exec();
}

void WorldListPage::on_actionJoin_triggered()
{
    const auto index = getSelectedWorld();
    if (index.isValid())
    {
        APPLICATION->launch(
            m_inst->shared_from_this(), true, false, nullptr,
            std::make_shared<MinecraftServerTarget>(
                MinecraftServerTarget::forWorld(
                    index.data(Qt::ToolTipRole).toString())));
    }
}

void WorldListPage::on_actionShortcut_triggered()
{
    const auto index = getSelectedWorld();
    if (index.isValid())
    {
        createDesktopShortcut(
            this, index.data(WorldList::NameRole).toString(),
            { "--launch=" + m_inst->id(),
              "--world=" + index.data(Qt::ToolTipRole).toString() });
    }
}

void WorldListPage::on_actionBackup_triggered()
{
    const auto index = getSelectedWorld();
    if (!index.isValid() || m_backingUp ||
        !worldSafetyNagQuestion(tr("Sauvegarder le monde")))
    {
        return;
    }
    const QString name = index.data(WorldList::NameRole).toString();
    const QString folder = index.data(Qt::ToolTipRole).toString();
    m_backingUp = true;
    ui->actionBackup->setEnabled(false);
    auto* watcher = new QFutureWatcher<QString>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [=]() {
        const QString error = watcher->result();
        watcher->deleteLater();
        m_backingUp = false;
        ui->actionBackup->setEnabled(getSelectedWorld().isValid());
        CustomMessageBox::selectable(
            this, tr("Sauvegarder le monde"),
            error.isEmpty()
                ? tr("« %1 » est sauvegardé.").arg(name)
                : tr("« %1 » n'est pas sauvegardé : %2.").arg(name, error),
            error.isEmpty() ? QMessageBox::Information : QMessageBox::Warning)
            ->exec();
    });
    watcher->setFuture(QtConcurrent::run([root = m_inst->gameRoot(), folder]() {
        const std::atomic_bool cancelled = false;
        return WorldBackup::create(root, folder, WorldBackup::Kind::Manual,
                                   cancelled);
    }));
}

void WorldListPage::on_actionRestore_triggered()
{
    // Toutes : un monde supprime n'est plus dans la liste.
    const auto backups = WorldBackup::list(m_inst->gameRoot());
    const QString title = tr("Restaurer une sauvegarde");
    if (backups.isEmpty())
    {
        CustomMessageBox::selectable(
            this, title, tr("Cette instance n'a pas encore de sauvegarde."),
            QMessageBox::Information)
            ->exec();
        return;
    }
    QStringList names;
    for (const auto& backup : backups)
    {
        names.append(backup.fileName());
    }
    bool ok = false;
    const QString chosen = QInputDialog::getItem(
        this, title,
        tr("La sauvegarde devient un nouveau monde. Rien n'est remplacé."),
        names, 0, false, &ok);
    if (!ok)
    {
        return;
    }
    World world(backups.at(names.indexOf(chosen)));
    m_worlds->stopWatching();
    const bool restored =
        world.isValid() && world.install(m_worlds->dir().absolutePath());
    m_worlds->startWatching();
    if (!restored)
    {
        CustomMessageBox::selectable(this, title,
                                     tr("Cette sauvegarde est illisible."),
                                     QMessageBox::Warning)
            ->exec();
    }
}

void WorldListPage::on_actionReset_Icon_triggered()
{
    auto proxiedIndex = getSelectedWorld();

    if (!proxiedIndex.isValid())
    {
        return;
    }

    if (m_worlds->resetIcon(proxiedIndex.row()))
    {
        ui->actionReset_Icon->setEnabled(false);
    }
}

QModelIndex WorldListPage::getSelectedWorld()
{
    auto index = ui->worldTreeView->selectionModel()->currentIndex();

    auto proxy = (QSortFilterProxyModel*)ui->worldTreeView->model();
    return proxy->mapToSource(index);
}

void WorldListPage::on_actionCopy_Seed_triggered()
{
    QModelIndex index = getSelectedWorld();

    if (!index.isValid())
    {
        return;
    }
    int64_t seed = m_worlds->data(index, WorldList::SeedRole).toLongLong();
    APPLICATION->clipboard()->setText(QString::number(seed));
}

void WorldListPage::on_actionMCEdit_triggered()
{
    if (m_mceditStarting)
    {
        return;
    }

    auto mcedit = APPLICATION->mcedit();

    const QString mceditPath = mcedit->path();

    QModelIndex index = getSelectedWorld();

    if (!index.isValid())
    {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Ouvrir le monde dans MCEdit")))
    {
        return;
    }

    auto fullPath = m_worlds->data(index, WorldList::FolderRole).toString();

    auto program = mcedit->getProgramPath();
    if (program.size())
    {
#ifdef Q_OS_WIN32
        if (!QProcess::startDetached(program, {fullPath}, mceditPath))
        {
            mceditError();
        }
#else
        m_mceditProcess.reset(new LoggedProcess());
        m_mceditProcess->setDetachable(true);
        connect(m_mceditProcess.get(), &LoggedProcess::stateChanged, this,
                &WorldListPage::mceditState);
        m_mceditProcess->start(program, {fullPath});
        m_mceditProcess->setWorkingDirectory(mceditPath);
        m_mceditStarting = true;
#endif
    }
    else
    {
        QMessageBox::warning(
            this->parentWidget(), tr("No MCEdit found or set up!"),
            tr("You do not have MCEdit set up or it was moved.\nYou can set it "
               "up in the global settings."));
    }
}

void WorldListPage::mceditError()
{
    QMessageBox::warning(
        this->parentWidget(), tr("MCEdit failed to start!"),
        tr("MCEdit failed to start.\nIt may be necessary to reinstall it."));
}

void WorldListPage::mceditState(LoggedProcess::State state)
{
    switch (state)
    {
        case LoggedProcess::NotRunning:
        case LoggedProcess::Starting:
            return;
        case LoggedProcess::Running:
        case LoggedProcess::Finished:
            m_mceditStarting = false;
            return;
        case LoggedProcess::FailedToStart:
        case LoggedProcess::Crashed:
        case LoggedProcess::Aborted:
            mceditError();
            return;
        default:
            qWarning() << "Invalid MCEdit state";
    }
}

void WorldListPage::worldChanged(const QModelIndex& /*current*/,
                                 const QModelIndex& /*previous*/)
{
    QModelIndex index = getSelectedWorld();
    bool enable = index.isValid();
    ui->actionCopy_Seed->setEnabled(enable);
    ui->actionMCEdit->setEnabled(enable);
    ui->actionRemove->setEnabled(enable);
    ui->actionCopy->setEnabled(enable);
    ui->actionRename->setEnabled(enable);
    ui->actionDatapacks->setEnabled(enable);
    ui->actionJoin->setEnabled(enable);
    ui->actionShortcut->setEnabled(enable);
    ui->actionBackup->setEnabled(enable && !m_backingUp);
    bool hasIcon = !index.data(WorldList::IconFileRole).isNull();
    ui->actionReset_Icon->setEnabled(enable && hasIcon);
}

void WorldListPage::on_actionAdd_triggered()
{
    auto list = GuiUtil::BrowseForFiles(displayName(),
                                        tr("Choisir un monde Minecraft (zip)"),
                                        tr("Monde Minecraft (*.zip)"),
                                        QString(), this->parentWidget());
    if (!list.empty())
    {
        m_worlds->stopWatching();
        for (const auto& filename : std::as_const(list))
        {
            m_worlds->installWorld(QFileInfo(filename));
        }
        m_worlds->startWatching();
    }
}

bool WorldListPage::isWorldSafe(QModelIndex)
{
    return !m_inst->isRunning();
}

bool WorldListPage::worldSafetyNagQuestion(const QString& actionType)
{
    if (!isWorldSafe(getSelectedWorld()))
    {
        auto result = QMessageBox::question(
            this, actionType,
            tr("Minecraft est ouvert : toucher à un monde maintenant peut "
               "l'abîmer.\nContinuer quand même ?"));
        if (result == QMessageBox::No)
        {
            return false;
        }
    }
    return true;
}

void WorldListPage::on_actionCopy_triggered()
{
    QModelIndex index = getSelectedWorld();
    if (!index.isValid())
    {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Dupliquer le monde")))
    {
        return;
    }

    // Take a copy, the world list can be reloaded while the dialog below is
    // shown, which frees the original
    auto worldVariant = m_worlds->data(index, WorldList::ObjectRole);
    World world = *(World*)worldVariant.value<void*>();
    bool ok = false;
    QString name = QInputDialog::getText(this, tr("Nom du monde"),
                                         tr("Nom de la copie"),
                                         QLineEdit::Normal, world.name(), &ok);

    if (ok && name.length() > 0)
    {
        world.install(m_worlds->dir().absolutePath(), name);
    }
}

void WorldListPage::on_actionRename_triggered()
{
    QModelIndex index = getSelectedWorld();
    if (!index.isValid())
    {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Renommer le monde")))
    {
        return;
    }

    // Take a copy, the world list can be reloaded while the dialog below is
    // shown, which frees the original
    auto worldVariant = m_worlds->data(index, WorldList::ObjectRole);
    World world = *(World*)worldVariant.value<void*>();

    bool ok = false;
    QString name = QInputDialog::getText(this, tr("Nom du monde"),
                                         tr("Nouveau nom"),
                                         QLineEdit::Normal, world.name(), &ok);

    if (ok && name.length() > 0)
    {
        world.rename(name);
    }
}

void WorldListPage::on_actionRefresh_triggered()
{
    m_worlds->update();
}

#include "WorldListPage.moc"

#include "moc_WorldListPage.cpp"
