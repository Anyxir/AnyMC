// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PolyMC - Minecraft Launcher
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
 *      Authors: Andrew Okin
 *               Peterix
 *               Orochimarufan <orochimarufan.x3@gmail.com>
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

#pragma once

#include <memory>

#include <QMainWindow>
#include <QList>
#include <QUrl>
#include <QString>
#include <QPoint>
#include <QModelIndex>
#include <QStackedWidget>

#include "BaseInstance.h"
#include "QObjectPtr.h"
#include "tasks/Task.h"
#include "updater/GoUpdate.h"

class LaunchController;
class QToolButton;
class InstanceProxyModel;
class LabeledToolButton;
class QLabel;
class ElidedLabel;
class MinecraftLauncher;
class BaseProfilerFactory;
class InstanceView;
class KonamiCode;
class InstanceTask;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    class Ui;

public:
    explicit MainWindow(QWidget* parent = 0);
    ~MainWindow();

    bool eventFilter(QObject* obj, QEvent* ev) override;
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

    void checkInstancePathForProblems();

    void updatesAllowedChanged(bool allowed);

    void droppedURLs(QList<QUrl> urls);
signals:
    void isClosing();

protected:
    QMenu* createPopupMenu() override;

private slots:
    void onCatToggled(bool);

    void keepInstanceToolbarVertical();

    void on_actionAbout_triggered();

    void on_actionAddInstance_triggered();

    void on_actionREDDIT_triggered();

    void on_actionDISCORD_triggered();

    void on_actionCopyInstance_triggered();

    void on_actionChangeInstGroup_triggered();

    void on_actionChangeInstIcon_triggered();

    void on_actionCreateShortcut_triggered();

    void on_changeIconButton_clicked(bool)
    {
        on_actionChangeInstIcon_triggered();
    }

    void on_actionViewInstanceFolder_triggered();

    void on_actionConfig_Folder_triggered();

    void on_actionViewSelectedInstFolder_triggered();

    void on_actionViewSelectedMCFolder_triggered();

    void refreshInstances();

    void on_actionViewCentralModsFolder_triggered();

    void checkForUpdates();

    void on_actionSettings_triggered();

    void on_actionManageAccounts_triggered();

    void on_actionReportBug_triggered();

    void on_actionOpenWiki_triggered();



    void on_actionLaunchInstance_triggered();

    void on_actionLaunchInstanceOffline_triggered();

    void on_actionLaunchInstanceDemo_triggered();

    void on_actionKillInstance_triggered();

    void on_actionPauseInstance_triggered();

    void on_actionResumeInstance_triggered();

    void on_actionDeleteInstance_triggered();

    void deleteGroup();
    void undoTrashInstance();

    void on_actionExportInstance_triggered();

    void on_actionRenameInstance_triggered();
    void on_renameButton_clicked(bool)
    {
        on_actionRenameInstance_triggered();
    }

    void on_actionEditInstance_triggered();

    void on_actionEditInstNotes_triggered();

    void on_actionMods_triggered();

    void on_actionWorlds_triggered();

    void on_actionScreenshots_triggered();

    void taskEnd();

    /**
     * called when an icon is changed in the icon model.
     */
    void iconUpdated(QString);

    void showInstanceContextMenu(const QPoint&);

    void updateMainToolBar();

    void updateToolsMenu();

    void instanceActivated(QModelIndex);

    void instanceChanged(const QModelIndex& current,
                         const QModelIndex& previous);

    void instanceSelectRequest(QString id);

    void instanceDataChanged(const QModelIndex& topLeft,
                             const QModelIndex& bottomRight);

    void selectionBad();

    /*!
     * Lance une tâche et la suivi pour l'indicateur de tâches + les toasts.
     * `title` est le libellé affiché ; vide = objectName puis describe().
     */
    void startTask(Task* task, const QString& title = QString());

    /*! Repli francais tant qu'AnyMC n'a pas sa traduction pour un libelle. */
    static QString frenchFallback(const QString& translated, const QString& french)
    {
        return translated.compare(french, Qt::CaseInsensitive) == 0 ? translated : french;
    }

    void updateAvailable(const GoUpdate::Status& status);

    void updateNotAvailable();

    void defaultAccountChanged();

    void changeActiveAccount();

    void repopulateAccountsMenu();


    void updateCat();

    /*!
     * Runs the DownloadTask and installs updates.
     */
    void downloadUpdates(GoUpdate::Status status);

    void konamiTriggered();

    void globalSettingsClosed();

    /* AnyMC Packs : catalogue, installation des paquets publies. */
    void reloadAnyMCPacks();
    void createShellFooter();
    void animateSectionChange(int index);
public slots:
    void anyMCPacksReady(const QVector<class AnyMCPack>& packs);
    void anyMCPacksFailed(const QString& reason);

    /*! Reapplique l'etat d'installation sur les cartes du catalogue. */
    void refreshPackStates();

    /*! Comptes (spec 5.4) : reconstruit ou resynchronise les cartes de la
     *  page Comptes. Publique : appelee aussi par la coquille (setupUi). */
    void refreshAccountCards();

    /*! Accueil (spec 5.1) : bienvenue, carte principale, recents, raccourcis,
     * etat vide. Publique : appelee aussi par la coquille (setupUi). */
    void refreshHome();

#ifndef Q_OS_MACOS
    void keyReleaseEvent(QKeyEvent* event) override;
#endif

    void refreshCurrentInstance(bool running);

private:
    void retranslateUi();

    /*! Filtres de la page Decouvrir (spec 5.3) : recherche + combos,
     *  repositionne les cartes (A la une + grille). */
    void applyPackFilters();

    void addInstance(QString url = QString());
    void activateInstance(InstancePtr instance);
    void setCatBackground(bool enabled);
    void updateInstanceToolIcon(QString new_icon);
    void setSelectedInstanceById(const QString& id);
    void updateStatusCenter();

    void selectFirstInstance();
    void focusInstanceSearch();
    void clearInstanceSearch();
    // Barre d'outils Instances (spec 5.2)
    void recomputeInstanceSizes();
    void refillInstanceLoaderFilter();
    void updateInstanceEmptyState();
    void syncInstanceSortCombo();
    void launchSelectedInstance();
    void launchSelectedInstanceOffline();
    void launchSelectedInstanceDemo();
    void launchSelectedInstanceWithProfiler(
        std::shared_ptr<BaseProfilerFactory> profiler, bool online);
    void onInstanceUpdateFailed(QString reason);
    void onSuspendStatusChanged();

    void runModalTask(Task* task);
    void instanceFromInstanceTask(InstanceTask* task);
    void finalizeInstance(InstancePtr inst);

private:
    std::unique_ptr<Ui> ui;

    // these are managed by Qt's memory management model!
    InstanceView* view = nullptr;
    InstanceProxyModel* proxymodel = nullptr;
    ElidedLabel* m_statusLeft = nullptr;
    QLabel* m_statusCenter = nullptr;
    QMenu* accountMenu = nullptr;
    QToolButton* accountMenuButton = nullptr;
    KonamiCode* secretEventFilter = nullptr;


    // Catalogue AnyMC Packs (page Decouvrir)
    class PackIndex* m_packIndex = nullptr;
    QVector<class AnyMCPack> m_anyMCPacks;
    /*! Catalogue recu pendant une installation : a recharger ensuite. */
    bool m_packReloadPending = false;

    // Suivi des taches + notifications (Jalon 2, remplacent l ecran
    // Telechargements supprime).
    class TaskFeedbackModel* m_taskFeedback = nullptr;
    class AnyMCToast* m_toasts = nullptr;

    InstancePtr m_selectedInstance;
    QString m_currentInstIcon;

    // managed by the application object
    Task* m_versionLoadTask = nullptr;
};
