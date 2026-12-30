// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PolyMC - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2022 Lenny McLennington <lenny@sneed.church>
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

#include "Application.h"
#include "BuildConfig.h"

#include "MainWindow.h"

#include <QVariant>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>
#include <QDateTime>
#include <QFontMetrics>
#include <QTimer>
#include <QLocale>
#include <QElapsedTimer>
#include <QItemSelectionModel>
#include <QStringList>
#include <QList>
#include <QDebug>

#include <QKeyEvent>
#include <QAction>
#include <QKeySequence>
#include <QIcon>
#include <QSize>

#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QWidget>
#include <QSizePolicy>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QTemporaryDir>
#include <QtConcurrentRun>
#include <QToolButton>
#include <QButtonGroup>
#include <QtConcurrentRun>
#include <QHash>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <QShortcut>
#include <QPushButton>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QGridLayout>
#include <QMessageBox>

#include <BaseInstance.h>
#include <InstanceList.h>
#include <FileSystem.h>
#include <icons/IconList.h>
#include <launch/LaunchTask.h>
#include <minecraft/MinecraftInstance.h>
#include <minecraft/auth/AccountList.h>
#include <minecraft/auth/MinecraftAccount.h>
#include <net/Mode.h>
// Alias pour pouvoir designer la classe malgre le parametre "MainWindow"
// qui la masque dans setupUi().
using ShellWindow = MainWindow;

// AnyMC n'embarque pas de fil d'actualites.
#include <settings/SettingsObject.h>
#include <tools/BaseProfiler.h>
#include <updater/DownloadTask.h>
#include <updater/ExternalUpdater.h>
#include <updater/UpdateChecker.h>
#include <DesktopServices.h>

#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/instanceview/InstanceDelegate.h"
#include "ui/instanceview/InstanceQuery.h"
#include "ui/instanceview/InstanceMeta.h"
#include <QPointer>
#include "ui/widgets/LabeledToolButton.h"
#include "ui/widgets/AnyMCSidebar.h"
#include "ui/themes/AnyMCStyle.h"

#include "ui/widgets/PageContainer.h"
#include "ui/widgets/PlayCard.h"
#include "ui/widgets/Glass.h"
#include "ui/DesktopShortcut.h"
#include "ui/ImageDecoder.h"
#include "Version.h"
#include "minecraft/launch/MinecraftServerTarget.h"
#include "ui/pages/DiscoverPage.h"
#include "ui/pages/SkinsPage.h"
#include "ui/InstanceWindow.h"
#include "ui/widgets/ElidedLabel.h"
#include "ui/widgets/EmptyState.h"
#include "ui/widgets/AnyMCToast.h"
#include "tasks/TaskFeedbackModel.h"
#include "ui/Motion.h"
#include "ui/widgets/SectionTransition.h"
#ifdef Q_OS_WIN
#include "ui/widgets/TitleBar.h"
#endif
#include "ui/widgets/AnimatedButton.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/IconPickerDialog.h"
#include "ui/dialogs/CopyInstanceDialog.h"
#include "ui/dialogs/UpdateDialog.h"
#include "ui/dialogs/ExportInstanceDialog.h"
#include "ui/dialogs/LoginDialog.h"
#include "ui/dialogs/MSALoginDialog.h"
#include "ui/dialogs/OfflineLoginDialog.h"
#include "minecraft/auth/AccountList.h"
#include "ui/widgets/AccountCard.h"

#include "UpdateController.h"
#include "KonamiCode.h"

#include "InstanceCopyTask.h"

#include "MMCTime.h"

#include <functional>
#include <utility>

namespace
{
bool isGroupCollapsed(const QString& group)
{
    return APPLICATION->instances()->isGroupCollapsed(group);
}

QString profileInUseFilter(const QString& profile, bool used)
{
    if (used)
    {
        return QObject::tr("%1 (in use)").arg(profile);
    }
    else
    {
        return profile;
    }
}
}  // namespace

// WHY: to hold the pre-translation strings together with the T pointer, so it
// can be retranslated without a lot of ugly code
template <typename T>
class Translated
{
public:
    Translated()
    {
    }
    Translated(QWidget* parent)
    {
        m_contained = new T(parent);
    }
    void setTooltipId(const char* tooltip)
    {
        m_tooltip = tooltip;
    }
    void setTextId(const char* text)
    {
        m_text = text;
    }
    operator T*()
    {
        return m_contained;
    }
    T* operator->()
    {
        return m_contained;
    }
    void retranslate()
    {
        if (m_text)
        {
            QString result;
            result = QApplication::translate("MainWindow", m_text);
            if (result.contains("%1"))
            {
                result = result.arg(BuildConfig.LAUNCHER_NAME);
            }
            m_contained->setText(result);
        }
        if (m_tooltip)
        {
            QString result;
            result = QApplication::translate("MainWindow", m_tooltip);
            if (result.contains("%1"))
            {
                result = result.arg(BuildConfig.LAUNCHER_NAME);
            }
            m_contained->setToolTip(result);
        }
    }

private:
    T* m_contained = nullptr;
    const char* m_text = nullptr;
    const char* m_tooltip = nullptr;
};
using TranslatedAction = Translated<QAction>;
using TranslatedToolButton = Translated<QToolButton>;

class TranslatedToolbar
{
public:
    TranslatedToolbar()
    {
    }
    TranslatedToolbar(QWidget* parent)
    {
        m_contained = new QToolBar(parent);
    }
    void setWindowTitleId(const char* title)
    {
        m_title = title;
    }
    operator QToolBar*()
    {
        return m_contained;
    }
    QToolBar* operator->()
    {
        return m_contained;
    }
    void retranslate()
    {
        if (m_title)
        {
            m_contained->setWindowTitle(
                QApplication::translate("MainWindow", m_title));
        }
    }

private:
    QToolBar* m_contained = nullptr;
    const char* m_title = nullptr;
};

class MainWindow::Ui
{
public:
    TranslatedAction actionAddInstance;
    // TranslatedAction actionRefresh;
    TranslatedAction actionCheckUpdate;
    TranslatedAction actionSettings;
    TranslatedAction actionManageAccounts;
    TranslatedAction actionLaunchInstance;
    TranslatedAction actionKillInstance;
    TranslatedAction actionPauseInstance;
    TranslatedAction actionResumeInstance;
    TranslatedAction actionRenameInstance;
    TranslatedAction actionChangeInstGroup;
    TranslatedAction actionChangeInstIcon;
    TranslatedAction actionCreateShortcut;
    TranslatedAction actionEditInstNotes;
    TranslatedAction actionEditInstance;
    TranslatedAction actionWorlds;
    TranslatedAction actionMods;
    TranslatedAction actionViewSelectedInstFolder;
    TranslatedAction actionViewSelectedMCFolder;
    TranslatedAction actionDeleteInstance;
    TranslatedAction actionConfig_Folder;
    TranslatedAction actionCopyInstance;
    TranslatedAction actionLaunchInstanceOffline;
    TranslatedAction actionLaunchInstanceDemo;
    TranslatedAction actionScreenshots;
    TranslatedAction actionExportInstance;
    QVector<TranslatedAction*> all_actions;

    LabeledToolButton* renameButton = nullptr;
    LabeledToolButton* changeIconButton = nullptr;

    QMenu* foldersMenu = nullptr;
    TranslatedToolButton foldersMenuButton;
    TranslatedAction actionViewInstanceFolder;
    TranslatedAction actionViewCentralModsFolder;

    QMenu* editMenu = nullptr;
    TranslatedAction actionUndoTrashInstance;

    QMenu* helpMenu = nullptr;
    TranslatedToolButton helpMenuButton;
    TranslatedAction actionReportBug;
    TranslatedAction actionDISCORD;
    TranslatedAction actionREDDIT;
    TranslatedAction actionAbout;

    TranslatedAction actionNoAccountsAdded;
    TranslatedAction actionNoDefaultAccount;

    QVector<TranslatedToolButton*> all_toolbuttons;

    QWidget* centralWidget = nullptr;
    QVBoxLayout* centralLayout = nullptr;
    QLineEdit* instanceSearch = nullptr;
    // Barre d'outils Instances (spec 5.2) : recherche, tri, filtre loader,
    // bascule grille/liste, action primaire.
    QWidget* instanceToolbarRow = nullptr;
    QComboBox* instanceSortCombo = nullptr;
    QComboBox* instanceLoaderCombo = nullptr;
    QToolButton* instanceGridButton = nullptr;
    QToolButton* instanceListButton = nullptr;
    class EmptyState* instanceEmpty = nullptr;
    QPushButton* instanceEmptyCreate = nullptr;
    QPushButton* instanceEmptyImport = nullptr;

    // AnyMC navigation shell
    QWidget* sidebarShell = nullptr;
    class AnyMCSidebar* sidebarWidget = nullptr;
    QStackedWidget* sectionStack = nullptr;
    class SectionTransition* m_transition = nullptr;

    QMenuBar* menuBar = nullptr;
    QMenu* fileMenu;
    QMenu* viewMenu;
    QMenu* profileMenu;

    // AnyMC navigation shell (sidebar + stacked sections)
    PageContainer* settingsPages = nullptr;
    class PlayCard* playCard = nullptr;
    // Page Jouer
    QLabel* homeTitle = nullptr;
    QLabel* homeSubtitle = nullptr;
    QLabel* homePlaytime = nullptr;
    QToolButton* moreButton = nullptr;
    QWidget* homeRecents = nullptr;
    QHBoxLayout* homeRecentsRow = nullptr;
    QLabel* homeInstancesTitle = nullptr;
    DiscoverPage* discoverPage = nullptr;
    QScrollArea* accountsScroll = nullptr;
    class QGridLayout* accountGrid = nullptr;
    class EmptyState* accountsEmpty = nullptr;
    QVector<class AccountCard*> m_accountCards;

    TranslatedAction actionCloseWindow;

    TranslatedAction actionOpenWiki;

    TranslatedToolbar mainToolBar;
    TranslatedToolbar instanceToolBar;
    QVector<TranslatedToolbar*> all_toolbars;

    void createMainToolbarActions(MainWindow* MainWindow)
    {
        actionAddInstance = TranslatedAction(MainWindow);
        actionAddInstance->setObjectName(QStringLiteral("actionAddInstance"));
        actionAddInstance->setIcon(APPLICATION->getThemedIcon("new"));
        actionAddInstance->setIconVisibleInMenu(false);
        actionAddInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Add Instanc&e..."));
        actionAddInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Add a new instance."));
        actionAddInstance->setShortcut(QKeySequence::New);
        all_actions.append(&actionAddInstance);

        actionViewInstanceFolder = TranslatedAction(MainWindow);
        actionViewInstanceFolder->setObjectName(
            QStringLiteral("actionViewInstanceFolder"));
        actionViewInstanceFolder->setIcon(
            APPLICATION->getThemedIcon("viewfolder"));
        actionViewInstanceFolder.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&View Instance Folder"));
        actionViewInstanceFolder.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Open the instance folder in a file browser."));
        all_actions.append(&actionViewInstanceFolder);

        actionViewCentralModsFolder = TranslatedAction(MainWindow);
        actionViewCentralModsFolder->setObjectName(
            QStringLiteral("actionViewCentralModsFolder"));
        actionViewCentralModsFolder->setIcon(
            APPLICATION->getThemedIcon("centralmods"));
        actionViewCentralModsFolder.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "View &Central Mods Folder"));
        actionViewCentralModsFolder.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Open the central mods folder in a file browser."));
        all_actions.append(&actionViewCentralModsFolder);

        foldersMenu = new QMenu(MainWindow);
        foldersMenu->setTitle(tr("F&olders"));
        foldersMenu->setToolTipsVisible(true);

        foldersMenu->addAction(actionViewInstanceFolder);
        foldersMenu->addAction(actionViewCentralModsFolder);

        foldersMenuButton = TranslatedToolButton(MainWindow);
        foldersMenuButton.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "F&olders"));
        foldersMenuButton.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Open one of the folders shared between instances."));
        foldersMenuButton->setMenu(foldersMenu);
        foldersMenuButton->setPopupMode(QToolButton::InstantPopup);
        foldersMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        foldersMenuButton->setIcon(APPLICATION->getThemedIcon("viewfolder"));
        foldersMenuButton->setFocusPolicy(Qt::NoFocus);
        all_toolbuttons.append(&foldersMenuButton);

        actionSettings = TranslatedAction(MainWindow);
        actionSettings->setObjectName(QStringLiteral("actionSettings"));
        actionSettings->setIcon(APPLICATION->getThemedIcon("settings"));
        actionSettings->setMenuRole(QAction::PreferencesRole);
        actionSettings.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Setti&ngs..."));
        actionSettings.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Change settings."));
        actionSettings->setShortcut(QKeySequence::Preferences);
        all_actions.append(&actionSettings);

        actionUndoTrashInstance = TranslatedAction(MainWindow);
        connect(actionUndoTrashInstance, &QAction::triggered, MainWindow,
                &MainWindow::undoTrashInstance);
        actionUndoTrashInstance->setObjectName(
            QStringLiteral("actionUndoTrashInstance"));
        actionUndoTrashInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Undo Last Instance Deletion"));
        actionUndoTrashInstance->setEnabled(
            APPLICATION->instances()->trashedSomething());
        actionUndoTrashInstance->setShortcut(QKeySequence("Ctrl+Z"));
        all_actions.append(&actionUndoTrashInstance);

        if (!BuildConfig.BUG_TRACKER_URL.isEmpty())
        {
            actionReportBug = TranslatedAction(MainWindow);
            actionReportBug->setObjectName(QStringLiteral("actionReportBug"));
            actionReportBug->setIcon(APPLICATION->getThemedIcon("bug"));
            actionReportBug.setTextId(
                QT_TRANSLATE_NOOP("MainWindow", "Report a &Bug..."));
            actionReportBug.setTooltipId(QT_TRANSLATE_NOOP(
                "MainWindow", "Open the bug tracker to report a bug with %1."));
            all_actions.append(&actionReportBug);
        }

        if (!BuildConfig.DISCORD_URL.isEmpty())
        {
            actionDISCORD = TranslatedAction(MainWindow);
            actionDISCORD->setObjectName(QStringLiteral("actionDISCORD"));
            actionDISCORD->setIcon(APPLICATION->getThemedIcon("discord"));
            actionDISCORD.setTextId(
                QT_TRANSLATE_NOOP("MainWindow", "&Discord Guild"));
            actionDISCORD.setTooltipId(
                QT_TRANSLATE_NOOP("MainWindow", "Open %1 Discord guild."));
            all_actions.append(&actionDISCORD);
        }

        if (!BuildConfig.SUBREDDIT_URL.isEmpty())
        {
            actionREDDIT = TranslatedAction(MainWindow);
            actionREDDIT->setObjectName(QStringLiteral("actionREDDIT"));
            actionREDDIT->setIcon(APPLICATION->getThemedIcon("reddit-alien"));
            actionREDDIT.setTextId(
                QT_TRANSLATE_NOOP("MainWindow", "Sub&reddit"));
            actionREDDIT.setTooltipId(
                QT_TRANSLATE_NOOP("MainWindow", "Open %1 subreddit."));
            all_actions.append(&actionREDDIT);
        }

        actionAbout = TranslatedAction(MainWindow);
        actionAbout->setObjectName(QStringLiteral("actionAbout"));
        actionAbout->setIcon(APPLICATION->getThemedIcon("about"));
        actionAbout->setMenuRole(QAction::AboutRole);
        actionAbout.setTextId(QT_TRANSLATE_NOOP("MainWindow", "&About %1"));
        actionAbout.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "View information about %1."));
        all_actions.append(&actionAbout);

        if (BuildConfig.UPDATER_ENABLED)
        {
            actionCheckUpdate = TranslatedAction(MainWindow);
            actionCheckUpdate->setObjectName(
                QStringLiteral("actionCheckUpdate"));
            actionCheckUpdate->setIcon(
                APPLICATION->getThemedIcon("checkupdate"));
            actionCheckUpdate.setTextId(
                QT_TRANSLATE_NOOP("MainWindow", "&Update..."));
            actionCheckUpdate.setTooltipId(QT_TRANSLATE_NOOP(
                "MainWindow", "Check for new updates for %1."));
            actionCheckUpdate->setMenuRole(QAction::ApplicationSpecificRole);
            all_actions.append(&actionCheckUpdate);
        }

        // profile menu and its actions
        actionManageAccounts = TranslatedAction(MainWindow);
        actionManageAccounts->setObjectName(
            QStringLiteral("actionManageAccounts"));
        actionManageAccounts.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Manage Accounts..."));
        // FIXME: no tooltip!
        actionManageAccounts->setCheckable(false);
        actionManageAccounts->setIcon(APPLICATION->getThemedIcon("accounts"));
        all_actions.append(&actionManageAccounts);
    }

    void createMainToolbar(QMainWindow* MainWindow)
    {
        mainToolBar = TranslatedToolbar(MainWindow);
        mainToolBar->hide();
        mainToolBar->setObjectName(QStringLiteral("mainToolBar"));
        mainToolBar->setMovable(true);
        mainToolBar->setAllowedAreas(Qt::TopToolBarArea |
                                     Qt::BottomToolBarArea);
        mainToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        mainToolBar->setFloatable(false);
        mainToolBar.setWindowTitleId(
            QT_TRANSLATE_NOOP("MainWindow", "Main Toolbar"));

        mainToolBar->addAction(actionAddInstance);

        mainToolBar->addSeparator();

        QWidgetAction* foldersButtonAction = new QWidgetAction(MainWindow);
        foldersButtonAction->setDefaultWidget(foldersMenuButton);
        mainToolBar->addAction(foldersButtonAction);

        mainToolBar->addAction(actionSettings);

        helpMenu = new QMenu(MainWindow);
        helpMenu->setToolTipsVisible(true);

        if (!BuildConfig.BUG_TRACKER_URL.isEmpty())
        {
            helpMenu->addAction(actionReportBug);
        }

        if (!BuildConfig.DISCORD_URL.isEmpty())
        {
            helpMenu->addAction(actionDISCORD);
        }

        if (!BuildConfig.SUBREDDIT_URL.isEmpty())
        {
            helpMenu->addAction(actionREDDIT);
        }

        helpMenu->addAction(actionAbout);

        helpMenuButton = TranslatedToolButton(MainWindow);
        helpMenuButton.setTextId(QT_TRANSLATE_NOOP("MainWindow", "Help"));
        helpMenuButton.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Get help with %1 or Minecraft."));
        helpMenuButton->setMenu(helpMenu);
        helpMenuButton->setPopupMode(QToolButton::InstantPopup);
        helpMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        helpMenuButton->setIcon(APPLICATION->getThemedIcon("help"));
        helpMenuButton->setFocusPolicy(Qt::NoFocus);
        all_toolbuttons.append(&helpMenuButton);
        QWidgetAction* helpButtonAction = new QWidgetAction(MainWindow);
        helpButtonAction->setDefaultWidget(helpMenuButton);
        mainToolBar->addAction(helpButtonAction);

        if (BuildConfig.UPDATER_ENABLED)
        {
            mainToolBar->addAction(actionCheckUpdate);
        }

        // AnyMC : la barre du haut est supprimee. Ses boutons (dossiers, aide,
        // comptes) sont deplaces dans la barre d'etat par
        // MainWindow::createShellFooter(). La barre est creee pour conserver
        // ses widgets mais reste cachee en permanence.
        mainToolBar->setParent(nullptr);
    }

    void createMenuBar(QMainWindow* MainWindow)
    {
        menuBar = new QMenuBar(MainWindow);
        menuBar->setVisible(
            APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());

        fileMenu = menuBar->addMenu(tr("&File"));
        // Workaround for QTBUG-94802
        // (https://bugreports.qt.io/browse/QTBUG-94802); also present for other
        // menus
        fileMenu->setSeparatorsCollapsible(false);
        fileMenu->addAction(actionAddInstance);
        fileMenu->addAction(actionLaunchInstance);
        fileMenu->addAction(actionLaunchInstanceOffline);
        fileMenu->addAction(actionLaunchInstanceDemo);
        fileMenu->addAction(actionKillInstance);
        fileMenu->addAction(actionPauseInstance);
        fileMenu->addAction(actionResumeInstance);
        fileMenu->addAction(actionCloseWindow);
        fileMenu->addSeparator();
        fileMenu->addAction(actionEditInstance);
        fileMenu->addAction(actionEditInstNotes);
        fileMenu->addAction(actionMods);
        fileMenu->addAction(actionWorlds);
        fileMenu->addAction(actionScreenshots);
        fileMenu->addAction(actionChangeInstGroup);
        fileMenu->addSeparator();
        fileMenu->addAction(actionViewSelectedMCFolder);
        fileMenu->addAction(actionConfig_Folder);
        fileMenu->addAction(actionViewSelectedInstFolder);
        fileMenu->addSeparator();
        fileMenu->addAction(actionExportInstance);
        fileMenu->addAction(actionDeleteInstance);
        fileMenu->addAction(actionCopyInstance);
        fileMenu->addSeparator();
        fileMenu->addAction(actionSettings);

        editMenu = menuBar->addMenu(tr("&Edit"));
        editMenu->addAction(actionUndoTrashInstance);

        viewMenu = menuBar->addMenu(tr("&View"));
        viewMenu->setSeparatorsCollapsible(false);

        menuBar->addMenu(foldersMenu);

        profileMenu = menuBar->addMenu(tr("&Profiles"));
        profileMenu->setSeparatorsCollapsible(false);
        profileMenu->addAction(actionManageAccounts);

        helpMenu = menuBar->addMenu(tr("&Help"));
        helpMenu->setSeparatorsCollapsible(false);
        helpMenu->addAction(actionAbout);
        // Lien wiki mort (polymc.org) retire : item masque sans URL d aide.
        if (!BuildConfig.HELP_URL.isEmpty())
        {
            helpMenu->addAction(actionOpenWiki);
        }
        helpMenu->addSeparator();
        if (!BuildConfig.BUG_TRACKER_URL.isEmpty())
        {
            helpMenu->addAction(actionReportBug);
        }
        if (!BuildConfig.DISCORD_URL.isEmpty())
        {
            helpMenu->addAction(actionDISCORD);
        }
        if (!BuildConfig.SUBREDDIT_URL.isEmpty())
        {
            helpMenu->addAction(actionREDDIT);
        }
        helpMenu->addSeparator();
        if (BuildConfig.UPDATER_ENABLED)
        {
            helpMenu->addAction(actionCheckUpdate);
        }

        MainWindow->setMenuBar(menuBar);
    }

    void createMenuActions(MainWindow* MainWindow)
    {
        actionCloseWindow = TranslatedAction(MainWindow);
        actionCloseWindow->setObjectName(QStringLiteral("actionCloseWindow"));
        actionCloseWindow.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Close &Window"));
        actionCloseWindow.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Close the current window"));
        actionCloseWindow->setShortcut(QKeySequence::Close);
        connect(actionCloseWindow, &QAction::triggered, APPLICATION,
                &Application::closeCurrentWindow);
        all_actions.append(&actionCloseWindow);

        actionOpenWiki = TranslatedAction(MainWindow);
        actionOpenWiki->setObjectName(QStringLiteral("actionOpenWiki"));
        actionOpenWiki.setTextId(QT_TRANSLATE_NOOP("MainWindow", "%1 &Help"));
        actionOpenWiki.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Open the %1 wiki"));
        connect(actionOpenWiki, &QAction::triggered, MainWindow,
                &MainWindow::on_actionOpenWiki_triggered);
        all_actions.append(&actionOpenWiki);
    }

    // "Instance actions" are actions that require an instance to be selected
    // (i.e. "new instance" is not here) Actions that also require other
    // conditions (e.g. a running instance) won't be changed.
    void setInstanceActionsEnabled(bool enabled)
    {
        actionEditInstance->setEnabled(enabled);
        actionEditInstNotes->setEnabled(enabled);
        actionMods->setEnabled(enabled);
        actionWorlds->setEnabled(enabled);
        actionScreenshots->setEnabled(enabled);
        actionChangeInstGroup->setEnabled(enabled);
        actionViewSelectedMCFolder->setEnabled(enabled);
        actionConfig_Folder->setEnabled(enabled);
        actionViewSelectedInstFolder->setEnabled(enabled);
        actionExportInstance->setEnabled(enabled);
        actionDeleteInstance->setEnabled(enabled);
        actionCopyInstance->setEnabled(enabled);
    }

    // AnyMC n'embarque pas de fil d'actualites : createNewsToolbar supprime.

    void createInstanceActions(QMainWindow* MainWindow)
    {
        // NOTE: not added to toolbar, but used for instance context menu (right
        // click)
        actionChangeInstIcon = TranslatedAction(MainWindow);
        actionChangeInstIcon->setObjectName(
            QStringLiteral("actionChangeInstIcon"));
        actionChangeInstIcon->setIcon(QIcon(":/icons/instances/grass"));
        actionChangeInstIcon->setIconVisibleInMenu(true);
        actionChangeInstIcon.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Change Icon"));
        actionChangeInstIcon.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Change the selected instance's icon."));
        all_actions.append(&actionChangeInstIcon);

        changeIconButton = new LabeledToolButton(MainWindow);
        changeIconButton->setObjectName(QStringLiteral("changeIconButton"));
        changeIconButton->setIcon(APPLICATION->getThemedIcon("news"));
        changeIconButton->setToolTip(actionChangeInstIcon->toolTip());
        changeIconButton->setSizePolicy(QSizePolicy::Expanding,
                                        QSizePolicy::Preferred);

        // NOTE: not added to toolbar, but used for instance context menu (right
        // click)
        actionRenameInstance = TranslatedAction(MainWindow);
        actionRenameInstance->setObjectName(
            QStringLiteral("actionRenameInstance"));
        actionRenameInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Rename"));
        actionRenameInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Rename the selected instance."));
        all_actions.append(&actionRenameInstance);

        // the rename label is inside the rename tool button
        renameButton = new LabeledToolButton(MainWindow);
        renameButton->setObjectName(QStringLiteral("renameButton"));
        renameButton->setToolTip(actionRenameInstance->toolTip());
        renameButton->setSizePolicy(QSizePolicy::Expanding,
                                    QSizePolicy::Preferred);

        actionLaunchInstance = TranslatedAction(MainWindow);
        actionLaunchInstance->setObjectName(
            QStringLiteral("actionLaunchInstance"));
        actionLaunchInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Launch"));
        actionLaunchInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Launch the selected instance."));
        all_actions.append(&actionLaunchInstance);

        actionLaunchInstanceOffline = TranslatedAction(MainWindow);
        actionLaunchInstanceOffline->setObjectName(
            QStringLiteral("actionLaunchInstanceOffline"));
        actionLaunchInstanceOffline.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Launch &Offline"));
        actionLaunchInstanceOffline.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Launch the selected instance in offline mode."));
        all_actions.append(&actionLaunchInstanceOffline);

        actionLaunchInstanceDemo = TranslatedAction(MainWindow);
        actionLaunchInstanceDemo->setObjectName(
            QStringLiteral("actionLaunchInstanceDemo"));
        actionLaunchInstanceDemo.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Launch &Demo"));
        actionLaunchInstanceDemo.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Launch the selected instance in demo mode."));
        all_actions.append(&actionLaunchInstanceDemo);

        actionKillInstance = TranslatedAction(MainWindow);
        actionKillInstance->setObjectName(QStringLiteral("actionKillInstance"));
        actionKillInstance->setDisabled(true);
        actionKillInstance.setTextId(QT_TRANSLATE_NOOP("MainWindow", "&Kill"));
        actionKillInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Kill the running instance"));
        actionKillInstance->setShortcut(QKeySequence(tr("Ctrl+K")));
        all_actions.append(&actionKillInstance);

        actionPauseInstance = TranslatedAction(MainWindow);
        actionPauseInstance->setObjectName(
            QStringLiteral("actionPauseInstance"));
        actionPauseInstance->setDisabled(true);
        actionPauseInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Pause"));
        actionPauseInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Pause the running instance"));
        all_actions.append(&actionPauseInstance);

        actionResumeInstance = TranslatedAction(MainWindow);
        actionResumeInstance->setObjectName(
            QStringLiteral("actionResumeInstance"));
        actionResumeInstance->setDisabled(true);
        actionResumeInstance->setVisible(false);
        actionResumeInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Resume"));
        actionResumeInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Resume the paused instance"));
        all_actions.append(&actionResumeInstance);

        actionEditInstance = TranslatedAction(MainWindow);
        actionEditInstance->setObjectName(QStringLiteral("actionEditInstance"));
        actionEditInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Edit Inst&ance..."));
        actionEditInstance.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Change the instance settings, mods and versions."));
        actionEditInstance->setShortcut(QKeySequence(tr("Ctrl+I")));
        all_actions.append(&actionEditInstance);

        actionEditInstNotes = TranslatedAction(MainWindow);
        actionEditInstNotes->setObjectName(
            QStringLiteral("actionEditInstNotes"));
        actionEditInstNotes.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "E&dit Notes..."));
        actionEditInstNotes.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Edit the notes for the selected instance."));
        all_actions.append(&actionEditInstNotes);

        actionMods = TranslatedAction(MainWindow);
        actionMods->setObjectName(QStringLiteral("actionMods"));
        actionMods.setTextId(QT_TRANSLATE_NOOP("MainWindow", "View &Mods"));
        actionMods.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "View the mods of this instance."));
        all_actions.append(&actionMods);

        actionWorlds = TranslatedAction(MainWindow);
        actionWorlds->setObjectName(QStringLiteral("actionWorlds"));
        actionWorlds.setTextId(QT_TRANSLATE_NOOP("MainWindow", "&View Worlds"));
        actionWorlds.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "View the worlds of this instance."));
        all_actions.append(&actionWorlds);

        actionScreenshots = TranslatedAction(MainWindow);
        actionScreenshots->setObjectName(QStringLiteral("actionScreenshots"));
        actionScreenshots.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Manage &Screenshots"));
        actionScreenshots.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "View and upload screenshots for this instance."));
        all_actions.append(&actionScreenshots);

        actionChangeInstGroup = TranslatedAction(MainWindow);
        actionChangeInstGroup->setObjectName(
            QStringLiteral("actionChangeInstGroup"));
        actionChangeInstGroup.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Change Group..."));
        actionChangeInstGroup.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Change the selected instance's group."));
        actionChangeInstGroup->setShortcut(QKeySequence(tr("Ctrl+G")));
        all_actions.append(&actionChangeInstGroup);

        // FIXME: Add a way to create shortcuts on Mac.
#ifndef __APPLE__
        actionCreateShortcut = TranslatedAction(MainWindow);
        actionCreateShortcut->setObjectName(
            QStringLiteral("actionCreateShortcut"));
        actionCreateShortcut.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Créer un raccourci sur le bureau"));
        actionCreateShortcut.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Create a desktop shortcut to launch the instance."));
        all_actions.append(&actionCreateShortcut);
#endif

        actionViewSelectedMCFolder = TranslatedAction(MainWindow);
        actionViewSelectedMCFolder->setObjectName(
            QStringLiteral("actionViewSelectedMCFolder"));
        actionViewSelectedMCFolder.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Minec&raft Folder"));
        actionViewSelectedMCFolder.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow",
                              "Open the selected instance's Minecraft folder "
                              "in a file browser."));
        actionViewSelectedMCFolder->setShortcut(QKeySequence(tr("Ctrl+M")));
        all_actions.append(&actionViewSelectedMCFolder);

        actionConfig_Folder = TranslatedAction(MainWindow);
        actionConfig_Folder->setObjectName(
            QStringLiteral("actionConfig_Folder"));
        actionConfig_Folder.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Confi&g Folder"));
        actionConfig_Folder.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Open the instance's config folder."));
        // Qt on macOS is "smart" and will eat up this action when added to the
        // menu bar because it starts with the word "config"... Docs:
        // https://doc.qt.io/qt-5/qmenubar.html#qmenubar-as-a-global-menu-bar
        actionConfig_Folder->setMenuRole(QAction::NoRole);
        all_actions.append(&actionConfig_Folder);

        actionViewSelectedInstFolder = TranslatedAction(MainWindow);
        actionViewSelectedInstFolder->setObjectName(
            QStringLiteral("actionViewSelectedInstFolder"));
        actionViewSelectedInstFolder.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "&Instance Folder"));
        actionViewSelectedInstFolder.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow",
            "Open the selected instance's root folder in a file browser."));
        all_actions.append(&actionViewSelectedInstFolder);

        actionExportInstance = TranslatedAction(MainWindow);
        actionExportInstance->setObjectName(
            QStringLiteral("actionExportInstance"));
        actionExportInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "E&xport Instance..."));
        actionExportInstance.setTooltipId(QT_TRANSLATE_NOOP(
            "MainWindow", "Export the selected instance as a zip file."));
        actionExportInstance->setShortcut(QKeySequence(tr("Ctrl+E")));
        all_actions.append(&actionExportInstance);

        actionDeleteInstance = TranslatedAction(MainWindow);
        actionDeleteInstance->setObjectName(
            QStringLiteral("actionDeleteInstance"));
        actionDeleteInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Dele&te Instance"));
        actionDeleteInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Delete the selected instance."));
        actionDeleteInstance->setShortcuts(
            {QKeySequence(tr("Backspace")), QKeySequence::Delete});
        actionDeleteInstance->setAutoRepeat(false);
        all_actions.append(&actionDeleteInstance);

        actionCopyInstance = TranslatedAction(MainWindow);
        actionCopyInstance->setObjectName(QStringLiteral("actionCopyInstance"));
        actionCopyInstance->setIcon(APPLICATION->getThemedIcon("copy"));
        actionCopyInstance.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "Cop&y Instance..."));
        actionCopyInstance.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "Copy the selected instance."));
        actionCopyInstance->setShortcut(QKeySequence(tr("Ctrl+D")));
        all_actions.append(&actionCopyInstance);

        setInstanceActionsEnabled(false);
    }

    void createInstanceToolbar(QMainWindow* MainWindow)
    {
        instanceToolBar = TranslatedToolbar(MainWindow);
        instanceToolBar->setObjectName(QStringLiteral("instanceToolBar"));
        // disabled until we have an instance selected
        instanceToolBar->setEnabled(false);
        instanceToolBar->setMovable(true);
        instanceToolBar->setAllowedAreas(Qt::LeftToolBarArea |
                                         Qt::RightToolBarArea);
        instanceToolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
        instanceToolBar->setFloatable(false);
        instanceToolBar->setWindowTitle(
            QT_TRANSLATE_NOOP("MainWindow", "Instance Toolbar"));

        instanceToolBar->addWidget(changeIconButton);
        instanceToolBar->addWidget(renameButton);

        instanceToolBar->addSeparator();

        instanceToolBar->addAction(actionLaunchInstance);
        instanceToolBar->addAction(actionKillInstance);
        instanceToolBar->addAction(actionPauseInstance);
        instanceToolBar->addAction(actionResumeInstance);

        instanceToolBar->addSeparator();

        instanceToolBar->addAction(actionEditInstance);
        instanceToolBar->addAction(actionEditInstNotes);
        instanceToolBar->addAction(actionMods);
        instanceToolBar->addAction(actionWorlds);
        instanceToolBar->addAction(actionScreenshots);
        instanceToolBar->addAction(actionChangeInstGroup);
#ifndef __APPLE__
        instanceToolBar->addAction(actionCreateShortcut);
#endif

        instanceToolBar->addSeparator();

        instanceToolBar->addAction(actionViewSelectedMCFolder);
        instanceToolBar->addAction(actionConfig_Folder);
        instanceToolBar->addAction(actionViewSelectedInstFolder);

        instanceToolBar->addSeparator();

        instanceToolBar->addAction(actionExportInstance);
        instanceToolBar->addAction(actionDeleteInstance);
        instanceToolBar->addAction(actionCopyInstance);

        all_toolbars.append(&instanceToolBar);
        // AnyMC : l ancienne barre d outils verticale est demontee (elle
        // imposait 200 px de large et coupait la vue d instances). Ses
        // actions restent dans le menu contextuel des cartes
        // (showInstanceContextMenu) et dans les menus : rien n est perdu.
        instanceToolBar->setParent(nullptr);
    }

    void setupUi(MainWindow* MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
        {
            MainWindow->setObjectName(QStringLiteral("MainWindow"));
        }
        MainWindow->resize(800, 600);
        MainWindow->setWindowIcon(APPLICATION->getThemedIcon("logo"));
        MainWindow->setWindowTitle(APPLICATION->applicationDisplayName());
#ifndef QT_NO_ACCESSIBILITY
        MainWindow->setAccessibleName(BuildConfig.LAUNCHER_NAME);
#endif

        createMainToolbarActions(MainWindow);
        createMenuActions(MainWindow);
        createInstanceActions(MainWindow);

        createMenuBar(MainWindow);

        createMainToolbar(MainWindow);

        centralWidget = new QWidget(MainWindow);
        centralWidget->setObjectName(QStringLiteral("centralWidget"));
        centralLayout = new QVBoxLayout(centralWidget);
        centralLayout->setSpacing(12);
        centralLayout->setObjectName(QStringLiteral("centralLayout"));
        centralLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        // Meme grille et meme fond que les autres sections.
        // A droite, 14 px de moins : la vue y loge sa barre de defilement.
        centralLayout->setContentsMargins(16, 8, 14, 4);
        centralWidget->setAttribute(Qt::WA_StyledBackground, true);

        // Barre d'outils Instances (spec 5.2) : recherche + tri + filtre +
        // grille/liste + action primaire « Nouvelle instance ».
        instanceToolbarRow = new QWidget(centralWidget);
        instanceToolbarRow->setObjectName(QStringLiteral("instanceToolbarRow"));
        auto* toolbarLayout = new QHBoxLayout(instanceToolbarRow);
        toolbarLayout->setContentsMargins(0, 0, 0, 0);
        toolbarLayout->setSpacing(8);

        instanceSearch = new QLineEdit(instanceToolbarRow);
        instanceSearch->setObjectName(QStringLiteral("instanceSearch"));
        instanceSearch->setPlaceholderText(
            QApplication::translate("MainWindow", "Search instances..."));
        instanceSearch->setAccessibleName(
            QApplication::translate("MainWindow", "Search instances"));
        instanceSearch->setClearButtonEnabled(true);
        instanceSearch->setFocusPolicy(Qt::StrongFocus);
        instanceSearch->setMinimumWidth(140);
        // Loupe en prefixe (SF magnifyingglass).
        auto* searchIcon = new QAction(
            APPLICATION->getThemedIcon(QStringLiteral("magnifyingglass")),
            QString(), instanceSearch);
        instanceSearch->addAction(searchIcon, QLineEdit::LeadingPosition);
        toolbarLayout->addWidget(instanceSearch, 1);

        instanceSortCombo = new QComboBox(instanceToolbarRow);
        instanceSortCombo->setObjectName(QStringLiteral("instanceSortCombo"));
        instanceSortCombo->setAccessibleName(
            QApplication::translate("MainWindow", "Sort instances"));
        instanceSortCombo->setToolTip(
            QApplication::translate("MainWindow", "Trier les instances"));
        instanceSortCombo->addItem(
            QApplication::translate("MainWindow", "Nom"),
            QStringLiteral("Name"));
        instanceSortCombo->addItem(
            QApplication::translate("MainWindow", "Version MC"),
            QStringLiteral("Version"));
        instanceSortCombo->addItem(
            QApplication::translate("MainWindow", "Dernier lancement"),
            QStringLiteral("LastLaunch"));
        instanceSortCombo->addItem(
            QApplication::translate("MainWindow", "Taille"),
            QStringLiteral("Size"));
        toolbarLayout->addWidget(instanceSortCombo);

        instanceLoaderCombo = new QComboBox(instanceToolbarRow);
        instanceLoaderCombo->setObjectName(
            QStringLiteral("instanceLoaderCombo"));
        instanceLoaderCombo->setAccessibleName(
            QApplication::translate("MainWindow", "Filter by loader"));
        instanceLoaderCombo->setToolTip(
            QApplication::translate("MainWindow", "Filtrer par chargeur"));
        instanceLoaderCombo->addItem(
            QApplication::translate("MainWindow", "Tous"), QString());
        toolbarLayout->addWidget(instanceLoaderCombo);

        instanceGridButton = new QToolButton(instanceToolbarRow);
        instanceGridButton->setObjectName(
            QStringLiteral("instanceGridButton"));
        instanceGridButton->setIcon(APPLICATION->getThemedIcon(
            QStringLiteral("square-grid-2x2")));
        instanceGridButton->setCheckable(true);
        instanceGridButton->setChecked(true);
        instanceGridButton->setAutoRaise(true);
        instanceGridButton->setToolTip(
            QApplication::translate("MainWindow", "Vue en grille"));
        instanceGridButton->setAccessibleName(
            QApplication::translate("MainWindow", "Vue en grille"));
        toolbarLayout->addWidget(instanceGridButton);

        instanceListButton = new QToolButton(instanceToolbarRow);
        instanceListButton->setObjectName(
            QStringLiteral("instanceListButton"));
        instanceListButton->setIcon(APPLICATION->getThemedIcon(
            QStringLiteral("liste")));
        instanceListButton->setCheckable(true);
        instanceListButton->setAutoRaise(true);
        instanceListButton->setToolTip(
            QApplication::translate("MainWindow", "Vue en liste"));
        instanceListButton->setAccessibleName(
            QApplication::translate("MainWindow", "Vue en liste"));
        toolbarLayout->addWidget(instanceListButton);

        auto* newBtn =
            new AnimatedButton(QApplication::translate("MainWindow", "Nouvelle instance"),
                               instanceToolbarRow);
        newBtn->setObjectName(QStringLiteral("newInstanceButton"));
        AnyMCStyle::setButtonVariant(newBtn, AnyMCStyle::ButtonVariant::Primary);
        connect(newBtn, &QPushButton::clicked, MainWindow,
                [MainWindow]() {
                    QMetaObject::invokeMethod(MainWindow,
                                              "on_actionAddInstance_triggered");
                });
        toolbarLayout->addWidget(newBtn);

        // AnyMC shell: permanent sidebar on the left, sections stacked on the
        // right. The instance view keeps its own page and is untouched.
        // Suivi des taches (modele) + hotesse de toasts : ils remplacent
        // l ecran Telechargements supprime au Jalon 2.
        MainWindow->m_taskFeedback = new TaskFeedbackModel(MainWindow);
        MainWindow->m_toasts = new AnyMCToast(MainWindow);
        QObject::connect(MainWindow->m_taskFeedback, &TaskFeedbackModel::finished, MainWindow,
                [MainWindow](const QString& title, bool success, const QString& reason) {
                    if (success)
                    {
                        MainWindow->m_toasts->showSuccess(
                            QApplication::translate("MainWindow", "Terminé : %1").arg(title));
                    }
                    else
                    {
                        MainWindow->m_toasts->showError(
                            QApplication::translate("MainWindow", "Échec : %1 — %2").arg(title, reason));
                    }
                });

        sidebarShell = new GlassBackdrop(MainWindow);
        sidebarShell->setObjectName(QStringLiteral("sidebarShell"));
        auto shellLayout = new QHBoxLayout(sidebarShell);
        // Le rail porte deja la marge de son ombre.
        shellLayout->setContentsMargins(4, 4, 0, 4);
        shellLayout->setSpacing(0);

        sidebarWidget = new AnyMCSidebar(sidebarShell);
        sidebarWidget->setTaskModel(MainWindow->m_taskFeedback);
        shellLayout->addWidget(sidebarWidget);

        sectionStack = m_transition = new SectionTransition(sidebarShell);
        sectionStack->setObjectName(QStringLiteral("sectionStack"));

        // L'ordre de la pile suit exactement AnyMCSidebar::Section :
        // Jouer, Decouvrir, Skins, Comptes, Reglages. Les pages d instance viennent apres.
        // Chaque page porte sa propre feuille de style : Qt ne peint les fonds
        // decrits par la feuille globale que pour les widgets qui la portent.
        // En-tete commun (spec 4.1) : titre + sous-titre a gauche, actions a
        // droite, meme grille sur les 5 sections.
        auto makeSectionHeader = [](QWidget* page, const QString& title,
                                    const QString& subtitle) {
            auto* header = new QWidget(page);
            header->setObjectName(QStringLiteral("sectionHeader"));
            auto* box = new QHBoxLayout(header);
            box->setContentsMargins(0, 0, 0, 0);
            box->setSpacing(8);
            auto* titles = new QVBoxLayout();
            titles->setSpacing(2);
            auto* label = new QLabel(title, header);
            label->setObjectName(QStringLiteral("sectionTitle"));
            titles->addWidget(label);
            auto* sub = new QLabel(subtitle, header);
            sub->setObjectName(QStringLiteral("sectionSubtitle"));
            // Wrap : la largeur min d un QLabel = largeur du texte ; sans
            // wrap, les sous-titres FR bloquaient le redimensionnement.
            sub->setWordWrap(true);
            titles->addWidget(sub);
            box->addLayout(titles, 1);
            // Rangee d actions a droite : le caller la remplit en retrouvant
            // le layout par son objectName (meme grille sur les 5 sections).
            auto* actions = new QHBoxLayout();
            actions->setSpacing(8);
            actions->setObjectName(QStringLiteral("sectionActions"));
            box->addLayout(actions);
            return header;
        };
        auto headerActions = [](QWidget* header) -> QHBoxLayout* {
            return qobject_cast<QHBoxLayout*>(header->findChild<QLayout*>(QStringLiteral("sectionActions")));
        };
        auto placeholder = [this, makeSectionHeader](const QString& objectName, const QString& title,
                                                     const QString& subtitle) {
            auto page = new QWidget(sectionStack);
            page->setObjectName(objectName);
            page->setAttribute(Qt::WA_StyledBackground, true);
            auto pageLayout = new QVBoxLayout(page);
            pageLayout->setContentsMargins(16, 8, 28, 24);
            pageLayout->setSpacing(16);
            pageLayout->addWidget(makeSectionHeader(page, title, subtitle));
            pageLayout->addStretch(1);
            return page;
        };

        // --- Jouer : reprendre, mes instances, dock de lancement ---
        {
            auto* top = new QWidget(centralWidget);
            auto* topBox = new QVBoxLayout(top);
            topBox->setContentsMargins(0, 0, 14, 0);
            topBox->setSpacing(12);

            auto* header = makeSectionHeader(top, QString(), QString());
            homeTitle = header->findChild<QLabel*>(QStringLiteral("sectionTitle"));
            homeSubtitle = header->findChild<QLabel*>(QStringLiteral("sectionSubtitle"));
            homePlaytime = new QLabel(header);
            homePlaytime->setObjectName(QStringLiteral("homePlaytime"));
            headerActions(header)->addWidget(homePlaytime);
            moreButton = new QToolButton(header);
            moreButton->setObjectName(QStringLiteral("pageMore"));
            moreButton->setIcon(APPLICATION->getThemedIcon("ellipsis"));
            moreButton->setIconSize(QSize(18, 18));
            moreButton->setPopupMode(QToolButton::InstantPopup);
            moreButton->setToolTip(QApplication::translate("MainWindow", "Plus d'actions"));
            moreButton->setAccessibleName(QApplication::translate("MainWindow", "Plus d'actions"));
            moreButton->setFocusPolicy(Qt::TabFocus);
            headerActions(header)->addWidget(moreButton);
            topBox->addWidget(header);

            // Jusqu a 3 cartes, reconstruites par refreshHome().
            homeRecents = new QWidget(top);
            homeRecents->setObjectName(QStringLiteral("homeRecents"));
            homeRecentsRow = new QHBoxLayout(homeRecents);
            homeRecentsRow->setContentsMargins(0, 2, 0, 6);
            homeRecentsRow->setSpacing(12);
            topBox->addWidget(homeRecents);

            homeInstancesTitle = new QLabel(QApplication::translate("MainWindow", "Mes instances"), top);
            homeInstancesTitle->setObjectName(QStringLiteral("homeSectionLabel"));
            topBox->addWidget(homeInstancesTitle);
            topBox->addWidget(instanceToolbarRow);
            centralLayout->addWidget(top);

            // Place sous la vue par le constructeur, une fois celle-ci creee.
            playCard = new PlayCard(centralWidget);
            connect(playCard, &PlayCard::playRequested, MainWindow,
                    [MainWindow]() {
                        // Lance, ou ouvre la console si la partie tourne deja.
                        if (MainWindow->m_selectedInstance)
                        {
                            MainWindow->activateInstance(MainWindow->m_selectedInstance);
                        }
                    });
            connect(playCard, &PlayCard::editRequested, MainWindow,
                    [MainWindow]() { QMetaObject::invokeMethod(MainWindow, "on_actionEditInstance_triggered"); });
        }
        sectionStack->addWidget(centralWidget);

        // --- Decouvrir : Modrinth ---
        discoverPage = new DiscoverPage(sectionStack);
        connect(discoverPage, &DiscoverPage::taskRequested, MainWindow, &ShellWindow::startTask);
        connect(discoverPage, &DiscoverPage::failed, MainWindow,
                [MainWindow](const QString& message) { MainWindow->m_toasts->showError(message); });
        connect(discoverPage, &DiscoverPage::modpackRequested, MainWindow,
                &ShellWindow::installModpack);
        sectionStack->addWidget(discoverPage);

        // --- Skins : comptes hors ligne, avec SkinsRestorer ---
        auto* skinsPage = new SkinsPage(sectionStack);
        connect(skinsPage, &SkinsPage::applied, MainWindow,
                [MainWindow](const QString& message) { MainWindow->m_toasts->showSuccess(message); });
        connect(skinsPage, &SkinsPage::failed, MainWindow,
                [MainWindow](const QString& message) { MainWindow->m_toasts->showError(message); });
        sectionStack->addWidget(skinsPage);

        // --- Comptes (spec 5.4) : grille de cartes, actions par carte,
        // etat vide. Les flux d authentification restent les dialogues
        // existants (MSA / Offline / Authlib Injector), inchange. ---
        auto accountsPage = placeholder("accountsPage", QApplication::translate("MainWindow", "Comptes"),
                                        QApplication::translate("MainWindow", "Profils Microsoft et comptes locaux."));
        {
            auto* box = qobject_cast<QVBoxLayout*>(accountsPage->layout());
            // Le ressort final du gabarit prendrait la moitie de la page et
            // pousserait les cartes vers le bas.
            delete box->takeAt(1);

            // Action d en-tete : Ajouter un compte (primaire) + menu des
            // flux existants.
            QPushButton* addAccountButton = nullptr;
            QMenu* addAccountMenu = nullptr;
            if (auto* header = qobject_cast<QWidget*>(box->itemAt(0)->widget()))
            {
                if (auto* actions = headerActions(header))
                {
                    addAccountButton = new AnimatedButton(QApplication::translate("MainWindow", "Ajouter un compte"), accountsPage);
                    AnyMCStyle::setButtonVariant(addAccountButton, AnyMCStyle::ButtonVariant::Primary);
                    addAccountMenu = new QMenu(addAccountButton);
                    addAccountMenu->addAction(QApplication::translate("MainWindow", "Microsoft"), MainWindow, [MainWindow]() {
                        auto account = MSALoginDialog::newAccount(
                            MainWindow, QApplication::translate("MainWindow", "Entrez l'email et le mot de passe de votre compte Microsoft."));
                        if (account)
                        {
                            auto accounts = APPLICATION->accounts();
                            accounts->addAccount(account);
                            if (accounts->count() == 1)
                            {
                                accounts->setDefaultAccount(account);
                            }
                        }
                    });
                    addAccountMenu->addAction(QApplication::translate("MainWindow", "Hors ligne"), MainWindow, [MainWindow]() {
                        if (!APPLICATION->accounts()->drmCheck())
                        {
                            CustomMessageBox::selectable(
                                MainWindow, QApplication::translate("MainWindow", "Erreur"),
                                QApplication::translate("MainWindow",
                                                        "Vous devez ajouter un compte Microsoft possédant Minecraft avant "
                                                        "d'ajouter un compte hors ligne."),
                                QMessageBox::Warning)
                                ->exec();
                            return;
                        }
                        auto account = OfflineLoginDialog::newAccount(
                            MainWindow, QApplication::translate("MainWindow", "Entrez le pseudo souhaité pour votre compte hors ligne."));
                        if (account)
                        {
                            auto accounts = APPLICATION->accounts();
                            accounts->addAccount(account);
                            if (accounts->count() == 1)
                            {
                                accounts->setDefaultAccount(account);
                            }
                        }
                    });
                    addAccountMenu->addAction(QApplication::translate("MainWindow", "Authlib Injector"), MainWindow, [MainWindow]() {
                        if (!APPLICATION->accounts()->drmCheck())
                        {
                            CustomMessageBox::selectable(
                                MainWindow, QApplication::translate("MainWindow", "Erreur"),
                                QApplication::translate("MainWindow",
                                                        "Vous devez ajouter un compte Microsoft possédant Minecraft avant "
                                                        "d'ajouter un compte Authlib Injector."),
                                QMessageBox::Warning)
                                ->exec();
                            return;
                        }
                        auto account = LoginDialog::newAccount(
                            MainWindow,
                            QApplication::translate("MainWindow",
                                                    "Entrez l'URL de base Authlib Injector, puis l'email et le mot de passe "
                                                    "de votre compte."),
                            AccountType::AuthlibInjector);
                        if (account)
                        {
                            auto accounts = APPLICATION->accounts();
                            accounts->addAccount(account);
                            if (accounts->count() == 1)
                            {
                                accounts->setDefaultAccount(account);
                            }
                        }
                    });
                    addAccountButton->setMenu(addAccountMenu);
                    actions->addWidget(addAccountButton);
                }
            }

            // Grille de cartes defilante : zone de defilement + conteneur
            // 3 colonnes. Les cartes sont placees par refreshAccountCards().
            accountsScroll = new QScrollArea(accountsPage);
            accountsScroll->setObjectName(QStringLiteral("accountsScroll"));
            accountsScroll->setWidgetResizable(true);
            accountsScroll->setFrameShape(QFrame::NoFrame);
            accountsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            auto* accountsContainer = new QWidget(accountsScroll);
            accountsContainer->setObjectName(QStringLiteral("accountsContainer"));
            auto* accountColumn = new QVBoxLayout(accountsContainer);
            accountColumn->setContentsMargins(0, 0, 0, 0);
            accountGrid = new QGridLayout();
            accountColumn->addLayout(accountGrid);
            accountColumn->addStretch(1);
            accountGrid->setContentsMargins(0, 0, 0, 0);
            accountGrid->setSpacing(12);
            accountGrid->setColumnStretch(0, 1);
            accountGrid->setColumnStretch(1, 1);
            accountGrid->setColumnStretch(2, 1);
            accountsScroll->setWidget(accountsContainer);
            box->addWidget(accountsScroll, 1);

            // Etat vide (spec 5.4) : EmptyState + Ajouter un compte.
            accountsEmpty = new EmptyState(accountsPage);
            accountsEmpty->setVisible(false);
            if (auto* emptyAdd = accountsEmpty->setAction(QApplication::translate("MainWindow", "Ajouter un compte")))
            {
                AnyMCStyle::setButtonVariant(emptyAdd, AnyMCStyle::ButtonVariant::Primary);
                if (addAccountButton)
                {
                    connect(emptyAdd, &QPushButton::clicked, addAccountButton, &QPushButton::showMenu);
                }
            }
            box->addWidget(accountsEmpty, 1);

            // Signaux de la liste : resynchronisation legeres (statut /
            // Actif) ou reconstruction (ajout / suppression).
            auto* accountList = APPLICATION->accounts().get();
            connect(accountList, &AccountList::listChanged, MainWindow,
                    [MainWindow]() { MainWindow->refreshAccountCards(); });
            connect(accountList, &AccountList::defaultAccountChanged, MainWindow,
                    [MainWindow]() { MainWindow->refreshAccountCards(); });
            connect(accountList, &QAbstractItemModel::dataChanged, MainWindow,
                    [MainWindow](const QModelIndex&, const QModelIndex&) { MainWindow->refreshAccountCards(); });

            MainWindow->refreshAccountCards();
        }
        sectionStack->addWidget(accountsPage);  // Comptes

        // --- Parametres : le conteneur existant des reglages globaux ---
        if (auto provider = APPLICATION->globalSettingsProvider())
        {
            settingsPages = new PageContainer(provider.get(), "launcher",
                                              sectionStack,
                                              /* scrollContent = */ true);
            settingsPages->setObjectName(QStringLiteral("settingsPage"));
            // Les pages de reglages ont un sizeHint large (995x947) qui
            // imposait sa taille a toute la fenetre. Le scroll vertical vit
            // desormais dans PageContainer (colonne de contenu seule) : la
            // nav des reglages et l'en-tete restent fixes, seule la zone de
            // contenu défile et la fenetre retrouve une taille normale.
            // En-tete commun (spec 4.1) au dessus du conteneur : la
            // grille de titre + sous-titre est identique sur les 5 sections.
            auto settingsShell = new QWidget(sectionStack);
            settingsShell->setObjectName(QStringLiteral("settingsShell"));
            settingsShell->setAttribute(Qt::WA_StyledBackground, true);
            auto shellBox = new QVBoxLayout(settingsShell);
            shellBox->setContentsMargins(16, 8, 28, 24);
            shellBox->setSpacing(16);
            shellBox->addWidget(makeSectionHeader(settingsShell,
                                                  QApplication::translate("MainWindow", "Réglages"),
                                                  QApplication::translate("MainWindow", "Le lanceur, Java et les options communes à toutes les instances.")));
            auto* surface = new QFrame(settingsShell);
            surface->setObjectName(QStringLiteral("contentSurface"));
            auto* surfaceBox = new QVBoxLayout(surface);
            surfaceBox->setContentsMargins(12, 12, 12, 12);
            surfaceBox->addWidget(settingsPages);
            shellBox->addWidget(surface, 1);
            sectionStack->addWidget(settingsShell);  // Parametres
        }
        else
        {
            sectionStack->addWidget(placeholder("settingsPage", QApplication::translate("MainWindow", "Réglages"),
                                                QApplication::translate("MainWindow", "Le lanceur, Java et les options communes à toutes les instances.")));
        }

        auto* column = new QVBoxLayout;
        column->setSpacing(0);
#ifdef Q_OS_WIN
        column->addWidget(new TitleBar(MainWindow, sidebarShell));
#else
        column->setContentsMargins(0, 20, 0, 0);
#endif
        column->addWidget(sectionStack, 1);
        shellLayout->addLayout(column, 1);

        connect(sidebarWidget, &AnyMCSidebar::sectionSelected, MainWindow, [this, MainWindow](AnyMCSidebar::Section section) {
            if (!MainWindow->closeInstancePage())
            {
                sidebarWidget->setCurrentSection(AnyMCSidebar::Home);
                return;
            }
            // Quitter les reglages embarques doit persister leur etat.
            if (sectionStack->currentIndex() == int(AnyMCSidebar::Settings) && settingsPages)
            {
                if (!settingsPages->prepareToClose())
                {
                    // On reste sur place : la sidebar doit le montrer.
                    sidebarWidget->setCurrentSection(AnyMCSidebar::Settings);
                    return;
                }
            }
            auto window = qobject_cast<ShellWindow*>(MainWindow);
            if (window)
            {
                window->animateSectionChange(int(section));
            }
            if (section == AnyMCSidebar::Home)
            {
                MainWindow->refreshHome();
            }
        });
        // setCurrentSection ne fait que le visuel (sans emit) : la pile est
        // deja sur la page 0 = Jouer.
        sidebarWidget->setCurrentSection(AnyMCSidebar::Home);

        MainWindow->setCentralWidget(sidebarShell);

        createInstanceToolbar(MainWindow);

        MainWindow->updateToolsMenu();

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    }  // setupUi

    void retranslateUi(MainWindow* MainWindow)
    {
        // all the actions
        for (auto* item : std::as_const(all_actions))
        {
            item->retranslate();
        }
        for (auto* item : std::as_const(all_toolbars))
        {
            item->retranslate();
        }
        for (auto* item : std::as_const(all_toolbuttons))
        {
            item->retranslate();
        }
        // submenu buttons
        foldersMenuButton->setText(tr("Folders"));
        helpMenuButton->setText(tr("Help"));
        if (instanceSearch)
        {
            // AnyMC n'a pas encore sa propre plateforme de traduction : tant
            // qu'un libelle n'est pas traduit, on retombe sur le francais,
            // langue de travail du projet.
            instanceSearch->setPlaceholderText(frenchFallback(tr("Search instances..."), tr("Rechercher une instance...")));
            instanceSearch->setAccessibleName(frenchFallback(tr("Search instances"), tr("Rechercher une instance")));
        }

        // playtime counter
        if (homePlaytime)
        {
            MainWindow->updateStatusCenter();
        }
    }  // retranslateUi
};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new MainWindow::Ui)
{
    ui->setupUi(this);

    // AnyMC : la barre du haut est supprimee, ses actions vivent dans le menu
    // « Plus » de la page Jouer.
    createMoreMenu();

    // La barre du haut et la menu bar restent cachées : sans widget visible
    // porteur, Qt n'active jamais les raccourcis window (Ctrl+N, Ctrl+E,
    // Ctrl+I...). On attache donc toutes les actions à la fenêtre principale.
    for (auto* wrapped : std::as_const(ui->all_actions))
    {
        addAction(*wrapped);
    }

    // Qt doesn't like vertical moving toolbars, so we have to force them...
    // See https://github.com/PolyMC/PolyMC/issues/493
    connect(ui->instanceToolBar.operator->(), &QToolBar::orientationChanged,
            this, &MainWindow::keepInstanceToolbarVertical);

    // OSX magic.
    setUnifiedTitleAndToolBarOnMac(true);

    // Global shortcuts
    {
        // FIXME: This is kinda weird. and bad. We need some kind of managed
        // shutdown.
        auto q = new QShortcut(QKeySequence::Quit, this);
        connect(q, &QShortcut::activated, qApp, &QCoreApplication::quit);
    }

    // Konami Code
    {
        secretEventFilter = new KonamiCode(this);
        connect(secretEventFilter, &KonamiCode::triggered, this,
                &MainWindow::konamiTriggered);
    }

    // AnyMC n'embarque pas de fil d'actualites : rien a charger ici.

    // Create the instance list widget
    {
        view = new InstanceView(ui->centralWidget);

        view->setSelectionMode(QAbstractItemView::SingleSelection);
        // FIXME: leaks ListViewDelegate
        view->setItemDelegate(new ListViewDelegate(view, this));
        view->setFrameShape(QFrame::NoFrame);
        // Fond de la page visible entre les cartes.
        view->viewport()->setAutoFillBackground(false);
        // do not show ugly blue border on the mac
        view->setAttribute(Qt::WA_MacShowFocusRect, false);

        view->installEventFilter(this);
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view, &QWidget::customContextMenuRequested, this,
                &MainWindow::showInstanceContextMenu);
        connect(view, &InstanceView::droppedURLs, this,
                &MainWindow::droppedURLs, Qt::QueuedConnection);

        proxymodel = new InstanceProxyModel(this);
        proxymodel->setSourceModel(APPLICATION->instances().get());
        proxymodel->sort(0);
        connect(proxymodel, &InstanceProxyModel::dataChanged, this,
                &MainWindow::instanceDataChanged);

        view->setModel(proxymodel);
        view->setSourceOfGroupCollapseStatus(&isGroupCollapsed);
        connect(view, &InstanceView::groupStateChanged,
                APPLICATION->instances().get(),
                &InstanceList::on_GroupStateChanged);
        ui->centralLayout->addWidget(view, 1);
    }
    // Instance search
    {
        connect(ui->instanceSearch, &QLineEdit::textChanged, proxymodel,
                &InstanceProxyModel::setSearchTerm);
        connect(ui->instanceSearch, &QLineEdit::returnPressed, this,
                &MainWindow::selectFirstInstance);

        auto focusSearch = new QShortcut(QKeySequence::Find, this);
        connect(focusSearch, &QShortcut::activated, this,
                &MainWindow::focusInstanceSearch);

        auto clearSearch = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(clearSearch, &QShortcut::activated, this,
                &MainWindow::clearInstanceSearch);

        // Filtre : le vide change aussi l'etat vide (pas de rowsInserted).
        connect(ui->instanceSearch, &QLineEdit::textChanged, this,
                [this](const QString&) { updateInstanceEmptyState(); });
    }
    // Barre d'outils Instances : tri, filtre loader, grille/liste, etat vide
    // (spec 5.2).
    {
        // Tri : source unique = reglage InstSortMode (partage LauncherPage).
        syncInstanceSortCombo();
        connect(ui->instanceSortCombo, &QComboBox::currentIndexChanged, this,
                [this](int index) {
                    APPLICATION->settings()->set(
                        "InstSortMode",
                        ui->instanceSortCombo->itemData(index).toString());
                    proxymodel->sort(0);
                });

        // Filtre loader : chargeurs presents dans la liste source.
        // Warm des profils d'abord (versions/loaders reels), puis remplissage.
        recomputeInstanceSizes();
        refillInstanceLoaderFilter();
        connect(ui->instanceLoaderCombo, &QComboBox::currentIndexChanged, this,
                [this](int index) {
                    proxymodel->setLoaderFilter(
                        ui->instanceLoaderCombo->itemData(index).toString());
                    updateInstanceEmptyState();
                });

        // Bascule grille/liste exclusive.
        auto* modeGroup = new QButtonGroup(this);
        modeGroup->setExclusive(true);
        modeGroup->addButton(ui->instanceGridButton);
        modeGroup->addButton(ui->instanceListButton);
        connect(ui->instanceGridButton, &QToolButton::toggled, this,
                [this](bool checked) {
                    if (checked)
                    {
                        view->setViewMode(InstanceViewMode::Grid);
                    }
                });
        connect(ui->instanceListButton, &QToolButton::toggled, this,
                [this](bool checked) {
                    if (checked)
                    {
                        view->setViewMode(InstanceViewMode::List);
                    }
                });

        // Etat vide (spec 5.2) : « Aucune instance » vs « Aucun résultat ».
        ui->instanceEmpty = new EmptyState(ui->centralWidget);
        ui->instanceEmpty->setVisible(false);
        ui->centralLayout->addWidget(ui->instanceEmpty, 1);
        ui->instanceEmptyCreate = ui->instanceEmpty->setAction(
            QApplication::translate("MainWindow", "Créer une instance"));
        connect(ui->instanceEmptyCreate, &QPushButton::clicked, this,
                [this]() {
                    QMetaObject::invokeMethod(
                        this, "on_actionAddInstance_triggered");
                });
        ui->instanceEmptyImport = ui->instanceEmpty->addSecondaryAction(
            QApplication::translate("MainWindow", "Importer un paquet"));
        connect(ui->instanceEmptyImport, &QPushButton::clicked, this,
                [this]() { QMetaObject::invokeMethod(this, "addInstance", QString()); });

        connect(proxymodel, &QAbstractItemModel::rowsInserted, this,
                [this]() { updateInstanceEmptyState(); });
        connect(proxymodel, &QAbstractItemModel::rowsRemoved, this,
                [this]() { updateInstanceEmptyState(); });
        connect(proxymodel, &QAbstractItemModel::modelReset, this,
                [this]() { updateInstanceEmptyState(); });
        connect(proxymodel, &QAbstractItemModel::layoutChanged, this,
                [this]() { updateInstanceEmptyState(); });

        // Tailles sur disque : calcul en arriere-plan, jamais dans le thread
        // UI (spec 5.2, R4).
        auto* sourceModel = APPLICATION->instances().get();
        connect(sourceModel, &QAbstractItemModel::rowsInserted, this, [this]() {
            recomputeInstanceSizes();
            refillInstanceLoaderFilter();
        });
        connect(sourceModel, &QAbstractItemModel::rowsRemoved, this, [this]() {
            recomputeInstanceSizes();
            refillInstanceLoaderFilter();
        });
        updateInstanceEmptyState();
        ui->centralLayout->addWidget(ui->playCard, 0, Qt::AlignHCenter);
    }
    // start instance when double-clicked
    connect(view, &InstanceView::activated, this,
            &MainWindow::instanceActivated);

    // track the selection -- update the instance toolbar
    connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this,
            &MainWindow::instanceChanged);

    // track icon changes and update the toolbar!
    connect(APPLICATION->icons().get(), &IconList::iconUpdated, this,
            &MainWindow::iconUpdated);

    // model reset -> selection is invalid. All the instance pointers are wrong.
    connect(APPLICATION->instances().get(), &InstanceList::dataIsInvalid, this,
            &MainWindow::selectionBad);

    // handle newly added instances
    connect(APPLICATION->instances().get(),
            &InstanceList::instanceSelectRequest, this,
            &MainWindow::instanceSelectRequest);

    // When the global settings page closes, we want to know about it and update
    // our state
    connect(APPLICATION, &Application::globalSettingsClosed, this,
            &MainWindow::globalSettingsClosed);

    // Add "manage accounts" button, right align
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->mainToolBar->addWidget(spacer);

    accountMenu = new QMenu(this);
    // Use undocumented property...
    // https://stackoverflow.com/questions/7121718/create-a-scrollbar-in-a-submenu-qt
    accountMenu->setStyleSheet("QMenu { menu-scrollable: 1; }");

    repopulateAccountsMenu();

    accountMenuButton = new QToolButton(this);
    accountMenuButton->setMenu(accountMenu);
    accountMenuButton->setPopupMode(QToolButton::InstantPopup);
    accountMenuButton->setObjectName(QStringLiteral("railAccount"));
    accountMenuButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    accountMenuButton->setIcon(APPLICATION->getThemedIcon("noaccount"));
    accountMenuButton->setIconSize(QSize(32, 32));
    accountMenuButton->setFixedSize(44, 44);
    accountMenuButton->setCursor(Qt::PointingHandCursor);
    accountMenuButton->setFocusPolicy(Qt::TabFocus);
    ui->sidebarWidget->setAccountButton(accountMenuButton);

    // Update the menu when the active account changes.
    connect(APPLICATION->accounts().get(), &AccountList::defaultAccountChanged,
            this, &MainWindow::defaultAccountChanged);
    connect(APPLICATION->accounts().get(), &AccountList::listChanged, this,
            &MainWindow::repopulateAccountsMenu);
    // Accueil (spec 5.1) : recents / etat vide suivent la liste d instances.
    connect(APPLICATION->instances().get(), &InstanceList::instancesChanged,
            this, &MainWindow::refreshHome);

    // Show initial account
    defaultAccountChanged();

    // TODO: refresh accounts here?
    // auto accounts = APPLICATION->accounts();

    if (BuildConfig.UPDATER_ENABLED)
    {
        bool updatesAllowed = APPLICATION->updatesAreAllowed();
        updatesAllowedChanged(updatesAllowed);

        // NOTE: calling the operator like that is an ugly hack to appease
        // ancient gcc...
        connect(ui->actionCheckUpdate.operator->(), &QAction::triggered, this,
                &MainWindow::checkForUpdates);

        // set up the updater object.
        auto updater = APPLICATION->updateChecker();
        connect(updater.get(), &UpdateChecker::updateAvailable, this,
                &MainWindow::updateAvailable);
        connect(updater.get(), &UpdateChecker::noUpdateFound, this,
                &MainWindow::updateNotAvailable);
        // if automatic update checks are allowed, start one.
        if (APPLICATION->settings()->get("AutoUpdate").toBool() &&
            updatesAllowed)
        {
            updater->checkForUpdate(
                APPLICATION->settings()->get("UpdateChannel").toString(),
                false);
        }

        if (APPLICATION->updateChecker()->getExternalUpdater())
        {
            connect(APPLICATION->updateChecker()->getExternalUpdater(),
                    &ExternalUpdater::canCheckForUpdatesChanged, this,
                    &MainWindow::updatesAllowedChanged);
        }
    }

    setSelectedInstanceById(
        APPLICATION->settings()->get("SelectedInstance").toString());

    connect(&m_recentScan, &QFutureWatcherBase::finished, this, [this]() {
        m_recentPlaces = m_recentScan.result();
        refreshHome();
    });
    refreshHome();

    // removing this looks stupid
    view->setFocus();

    retranslateUi();
}

// macOS always has a native menu bar, so these fixes are not applicable
// Other systems may or may not have a native menu bar (most do not - it seems
// like only Ubuntu Unity does)
#ifndef Q_OS_MACOS
void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Alt &&
        !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool())
    {
        ui->menuBar->setVisible(!ui->menuBar->isVisible());
    }
    else
    {
        QMainWindow::keyReleaseEvent(event);
    }
}
#endif

void MainWindow::keepInstanceToolbarVertical()
{
    ui->instanceToolBar->setOrientation(Qt::Vertical);
}

void MainWindow::retranslateUi()
{
    auto accounts = APPLICATION->accounts();
    MinecraftAccountPtr defaultAccount = accounts->defaultAccount();
    if (defaultAccount)
    {
        auto profileLabel = profileInUseFilter(defaultAccount->profileName(),
                                               defaultAccount->isInUse());
        setAccountLabel(profileLabel);
    }
    else
    {
        setAccountLabel(tr("Aucun compte"));
    }

    ui->retranslateUi(this);
}

MainWindow::~MainWindow()
{
}

QMenu* MainWindow::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->mainToolBar->toggleViewAction());
    return filteredMenu;
}

void MainWindow::konamiTriggered()
{
    qDebug() << "Super Secret Mode ACTIVATED!";
}

void MainWindow::showInstanceContextMenu(const QPoint& pos)
{
    // The actions made here belong to the menu, so they are gone with it
    // instead of piling up on every right click
    QMenu myMenu;
    QList<QAction*> actions;

    QAction* actionSep = new QAction("", &myMenu);
    actionSep->setSeparator(true);

    bool onInstance = view->indexAt(pos).isValid() && m_selectedInstance;
    if (onInstance)
    {
        actions = ui->instanceToolBar->actions();

        // replace the change icon widget with an actual action
        actions.replace(0, ui->actionChangeInstIcon);

        // replace the rename widget with an actual action
        actions.replace(1, ui->actionRenameInstance);

        // add header
        actions.prepend(actionSep);
        QAction* actionVoid = new QAction(m_selectedInstance->name(), &myMenu);
        actionVoid->setEnabled(false);
        actions.prepend(actionVoid);
    }
    else
    {
        auto group = view->groupNameAt(pos);

        QAction* actionVoid = new QAction(BuildConfig.LAUNCHER_NAME, &myMenu);
        actionVoid->setEnabled(false);

        QAction* actionCreateInstance =
            new QAction(tr("Create instance"), &myMenu);
        actionCreateInstance->setToolTip(ui->actionAddInstance->toolTip());
        if (!group.isNull())
        {
            QVariantMap groupData;
            groupData["group"] = group;
            actionCreateInstance->setData(groupData);
        }

        connect(actionCreateInstance, &QAction::triggered, this,
                &MainWindow::on_actionAddInstance_triggered);

        actions.prepend(actionSep);
        actions.prepend(actionVoid);
        actions.append(actionCreateInstance);
        if (!group.isNull())
        {
            QAction* actionDeleteGroup =
                new QAction(tr("Delete group '%1'").arg(group), &myMenu);
            QVariantMap groupData;
            groupData["group"] = group;
            actionDeleteGroup->setData(groupData);
            connect(actionDeleteGroup, &QAction::triggered, this,
                    &MainWindow::deleteGroup);
            actions.append(actionDeleteGroup);
        }

        QAction* actionUndoTrashInstance =
            new QAction("Undo last trash instance", &myMenu);
        connect(actionUndoTrashInstance, &QAction::triggered, this,
                &MainWindow::undoTrashInstance);
        actionUndoTrashInstance->setEnabled(
            APPLICATION->instances()->trashedSomething());
        actions.append(actionUndoTrashInstance);
    }
    myMenu.addActions(actions);
    /*
    if (onInstance)
        myMenu.setEnabled(m_selectedInstance->canLaunch());
    */
    myMenu.exec(view->mapToGlobal(pos));
}

void MainWindow::updateMainToolBar()
{
    ui->menuBar->setVisible(
        APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());
    // AnyMC : la barre du haut est supprimee definitivement.
    ui->mainToolBar->hide();
}

void MainWindow::selectFirstInstance()
{
    auto first = proxymodel->index(0, 0);
    if (first.isValid())
    {
        view->selectionModel()->setCurrentIndex(
            first, QItemSelectionModel::ClearAndSelect);
    }
}

void MainWindow::focusInstanceSearch()
{
    ui->instanceSearch->setFocus();
}

void MainWindow::clearInstanceSearch()
{
    if (ui->instanceSearch->hasFocus() && !ui->instanceSearch->text().isEmpty())
    {
        ui->instanceSearch->clear();
        view->setFocus();
    }
}

void MainWindow::launchSelectedInstance()
{
    APPLICATION->launch(m_selectedInstance, true, false);
}

void MainWindow::launchSelectedInstanceOffline()
{
    APPLICATION->launch(m_selectedInstance, false, false);
}

void MainWindow::launchSelectedInstanceDemo()
{
    APPLICATION->launch(m_selectedInstance, false, true);
}

void MainWindow::launchSelectedInstanceWithProfiler(
    std::shared_ptr<BaseProfilerFactory> profiler, bool online)
{
    APPLICATION->launch(m_selectedInstance, online, false, profiler.get());
}

void MainWindow::updateToolsMenu()
{
    QToolButton* launchButton = dynamic_cast<QToolButton*>(
        ui->instanceToolBar->widgetForAction(ui->actionLaunchInstance));

    bool currentInstanceRunning =
        m_selectedInstance && m_selectedInstance->isRunning();

    ui->actionLaunchInstance->setDisabled(!m_selectedInstance ||
                                          currentInstanceRunning);
    ui->actionLaunchInstanceOffline->setDisabled(!m_selectedInstance ||
                                                 currentInstanceRunning);
    ui->actionLaunchInstanceDemo->setDisabled(!m_selectedInstance ||
                                              currentInstanceRunning);

    QMenu* launchMenu = ui->actionLaunchInstance->menu();
    launchButton->setPopupMode(QToolButton::MenuButtonPopup);
    if (launchMenu)
    {
        launchMenu->clear();
    }
    else
    {
        launchMenu = new QMenu(this);
    }

    QAction* normalLaunch = launchMenu->addAction(tr("Launch"));
    normalLaunch->setShortcut(QKeySequence::Open);
    QAction* normalLaunchOffline = launchMenu->addAction(tr("Launch Offline"));
    normalLaunchOffline->setShortcut(QKeySequence(tr("Ctrl+Shift+O")));
    QAction* normalLaunchDemo = launchMenu->addAction(tr("Launch Demo"));
    normalLaunchDemo->setShortcut(QKeySequence(tr("Ctrl+Alt+O")));
    if (m_selectedInstance)
    {
        normalLaunch->setEnabled(m_selectedInstance->canLaunch());
        normalLaunchOffline->setEnabled(m_selectedInstance->canLaunch());
        normalLaunchDemo->setEnabled(m_selectedInstance->canLaunch());

        connect(normalLaunch, &QAction::triggered, this,
                &MainWindow::launchSelectedInstance);
        connect(normalLaunchOffline, &QAction::triggered, this,
                &MainWindow::launchSelectedInstanceOffline);
        connect(normalLaunchDemo, &QAction::triggered, this,
                &MainWindow::launchSelectedInstanceDemo);
    }
    else
    {
        normalLaunch->setDisabled(true);
        normalLaunchOffline->setDisabled(true);
        normalLaunchDemo->setDisabled(true);
    }

    // Disable demo-mode if not available.
    auto instance = dynamic_cast<MinecraftInstance*>(m_selectedInstance.get());
    if (instance)
    {
        normalLaunchDemo->setEnabled(instance->supportsDemo());
    }

    QString profilersTitle = tr("Profilers");
    launchMenu->addSeparator()->setText(profilersTitle);
    for (const auto& profiler : APPLICATION->profilers().values())
    {
        QAction* profilerAction = launchMenu->addAction(profiler->name());
        QAction* profilerOfflineAction =
            launchMenu->addAction(tr("%1 Offline").arg(profiler->name()));
        QString error;
        if (!profiler->check(&error))
        {
            profilerAction->setDisabled(true);
            profilerOfflineAction->setDisabled(true);
            QString profilerToolTip =
                tr("Profiler not setup correctly. Go into settings, \"External "
                   "Tools\".");
            profilerAction->setToolTip(profilerToolTip);
            profilerOfflineAction->setToolTip(profilerToolTip);
        }
        else if (m_selectedInstance)
        {
            profilerAction->setEnabled(m_selectedInstance->canLaunch());
            profilerOfflineAction->setEnabled(m_selectedInstance->canLaunch());

            connect(profilerAction, &QAction::triggered,
                    std::bind(&MainWindow::launchSelectedInstanceWithProfiler,
                              this, profiler, true));
            connect(profilerOfflineAction, &QAction::triggered,
                    std::bind(&MainWindow::launchSelectedInstanceWithProfiler,
                              this, profiler, false));
        }
        else
        {
            profilerAction->setDisabled(true);
            profilerOfflineAction->setDisabled(true);
        }
    }
    ui->actionLaunchInstance->setMenu(launchMenu);
}

void MainWindow::setAccountLabel(const QString& label)
{
    accountMenuButton->setToolTip(label);
    accountMenuButton->setAccessibleName(tr("Compte : %1").arg(label));
}

void MainWindow::repopulateAccountsMenu()
{
    // The account actions are owned by accountMenu. Delete them later instead
    // of letting clear() delete them right away: this runs when one of them
    // gets triggered, while that action is still emitting its signals.
    ui->profileMenu->clear();
    for (auto* action : accountMenu->actions())
    {
        accountMenu->removeAction(action);
        if (action->parent() == accountMenu)
        {
            action->deleteLater();
        }
    }

    auto accounts = APPLICATION->accounts();
    MinecraftAccountPtr defaultAccount = accounts->defaultAccount();

    QString active_profileId = "";
    if (defaultAccount)
    {
        // this can be called before accountMenuButton exists
        if (accountMenuButton)
        {
            auto profileLabel = profileInUseFilter(
                defaultAccount->profileName(), defaultAccount->isInUse());
            setAccountLabel(profileLabel);
        }
    }

    ui->all_actions.removeAll(&ui->actionNoAccountsAdded);
    if (accounts->count() <= 0)
    {
        ui->actionNoAccountsAdded = TranslatedAction(accountMenu);
        ui->actionNoAccountsAdded->setObjectName(
            QStringLiteral("actionNoAccountsAdded"));
        ui->actionNoAccountsAdded.setTextId(
            QT_TRANSLATE_NOOP("MainWindow", "No accounts added!"));
        ui->actionNoAccountsAdded->setEnabled(false);
        accountMenu->addAction(ui->actionNoAccountsAdded);
        ui->profileMenu->addAction(ui->actionNoAccountsAdded);
        ui->all_actions.append(&ui->actionNoAccountsAdded);
    }
    else
    {
        // TODO: Nicer way to iterate?
        for (int i = 0; i < accounts->count(); i++)
        {
            MinecraftAccountPtr account = accounts->at(i);
            auto profileLabel =
                profileInUseFilter(account->profileName(), account->isInUse());
            // Owned by the menu, so they get deleted when the menu is rebuilt
            // instead of piling up
            QAction* action = new QAction(profileLabel, accountMenu);
            action->setData(i);
            action->setCheckable(true);
            if (defaultAccount == account)
            {
                action->setChecked(true);
            }

            auto face = account->getFace();
            if (!face.isNull())
            {
                action->setIcon(face);
            }
            else
            {
                action->setIcon(APPLICATION->getThemedIcon("noaccount"));
            }

            const int highestNumberKey = 9;
            if (i < highestNumberKey)
            {
                action->setShortcut(QKeySequence(tr("Ctrl+%1").arg(i + 1)));
            }

            accountMenu->addAction(action);
            ui->profileMenu->addAction(action);
            connect(action, &QAction::triggered, this,
                    &MainWindow::changeActiveAccount);
        }
    }

    accountMenu->addSeparator();
    ui->profileMenu->addSeparator();

    ui->all_actions.removeAll(&ui->actionNoDefaultAccount);
    ui->actionNoDefaultAccount = TranslatedAction(accountMenu);
    ui->actionNoDefaultAccount->setObjectName(
        QStringLiteral("actionNoDefaultAccount"));
    ui->actionNoDefaultAccount.setTextId(
        QT_TRANSLATE_NOOP("MainWindow", "No Default Account"));
    ui->actionNoDefaultAccount->setCheckable(true);
    ui->actionNoDefaultAccount->setIcon(
        APPLICATION->getThemedIcon("noaccount"));
    ui->actionNoDefaultAccount->setData(-1);
    ui->actionNoDefaultAccount->setShortcut(QKeySequence(tr("Ctrl+0")));
    if (!defaultAccount)
    {
        ui->actionNoDefaultAccount->setChecked(true);
    }

    accountMenu->addAction(ui->actionNoDefaultAccount);
    ui->profileMenu->addAction(ui->actionNoDefaultAccount);
    connect(ui->actionNoDefaultAccount, &QAction::triggered, this,
            &MainWindow::changeActiveAccount);
    ui->all_actions.append(&ui->actionNoDefaultAccount);
    ui->actionNoDefaultAccount.retranslate();

    accountMenu->addSeparator();
    ui->profileMenu->addSeparator();
    accountMenu->addAction(ui->actionManageAccounts);
    ui->profileMenu->addAction(ui->actionManageAccounts);
}

void MainWindow::updatesAllowedChanged(bool allowed)
{
    if (!BuildConfig.UPDATER_ENABLED)
    {
        return;
    }
    ui->actionCheckUpdate->setEnabled(allowed);
}

/*
 * Assumes the sender is a QAction
 */
void MainWindow::changeActiveAccount()
{
    QAction* sAction = (QAction*)sender();

    // Profile's associated Mojang username
    if (sAction->data().userType() != QMetaType::Int)
    {
        return;
    }

    QVariant actionData = sAction->data();
    bool valid = false;
    int index = actionData.toInt(&valid);
    if (!valid)
    {
        index = -1;
    }
    auto accounts = APPLICATION->accounts();
    accounts->setDefaultAccount(index == -1 ? nullptr : accounts->at(index));
    defaultAccountChanged();
}

void MainWindow::defaultAccountChanged()
{
    repopulateAccountsMenu();

    MinecraftAccountPtr account = APPLICATION->accounts()->defaultAccount();

    // FIXME: this needs adjustment for MSA
    if (account && account->profileName() != "")
    {
        auto profileLabel =
            profileInUseFilter(account->profileName(), account->isInUse());
        setAccountLabel(profileLabel);
        auto face = account->getFace();
        if (face.isNull())
        {
            accountMenuButton->setIcon(APPLICATION->getThemedIcon("noaccount"));
        }
        else
        {
            accountMenuButton->setIcon(face);
        }
        return;
    }

    // Set the icon to the "no account" icon.
    accountMenuButton->setIcon(APPLICATION->getThemedIcon("noaccount"));
    setAccountLabel(tr("Aucun compte"));
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == view)
    {
        if (ev->type() == QEvent::KeyPress)
        {
            secretEventFilter->input(ev);
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
            switch (keyEvent->key())
            {
                    /*
                case Qt::Key_Enter:
                case Qt::Key_Return:
                    activateInstance(m_selectedInstance);
                    return true;
                    */
                case Qt::Key_Delete:
                    on_actionDeleteInstance_triggered();
                    return true;
                case Qt::Key_F5:
                    refreshInstances();
                    return true;
                case Qt::Key_F2:
                    on_actionRenameInstance_triggered();
                    return true;
                default:
                    break;
            }
        }
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::updateAvailable(const GoUpdate::Status& status)
{
    if (!APPLICATION->updatesAreAllowed())
    {
        updateNotAvailable();
        return;
    }
    UpdateDialog dlg(true, this);
    UpdateAction action = (UpdateAction)dlg.exec();
    switch (action)
    {
        case UPDATE_LATER:
            qDebug() << "Update will be installed later.";
            break;
        case UPDATE_NOW:
            downloadUpdates(status);
            break;
    }
}

void MainWindow::updateNotAvailable()
{
    UpdateDialog dlg(false, this);
    dlg.exec();
}

QList<int> stringToIntList(const QString& string)
{
    QStringList split = string.split(',', Qt::SkipEmptyParts);
    QList<int> out;
    for (int i = 0; i < split.size(); ++i)
    {
        out.append(split.at(i).toInt());
    }
    return out;
}
QString intListToString(const QList<int>& list)
{
    QStringList slist;
    for (int i = 0; i < list.size(); ++i)
    {
        slist.append(QString::number(list.at(i)));
    }
    return slist.join(',');
}

void MainWindow::downloadUpdates(GoUpdate::Status status)
{
    if (!APPLICATION->updatesAreAllowed())
    {
        return;
    }
    qDebug() << "Downloading updates.";
    ProgressDialog updateDlg(this);
    status.rootPath = APPLICATION->root();

    auto dlPath = FS::PathCombine(APPLICATION->root(), "update", "XXXXXX");
    if (!FS::ensureFilePathExists(dlPath))
    {
        CustomMessageBox::selectable(
            this, tr("Error"),
            tr("Couldn't create folder for update downloads:\n%1").arg(dlPath),
            QMessageBox::Warning)
            ->show();
    }
    GoUpdate::DownloadTask updateTask(APPLICATION->network(), status, dlPath,
                                      &updateDlg);
    // If the task succeeds, install the updates.
    if (updateDlg.execWithTask(&updateTask))
    {
        /**
         * NOTE: This disables launching instances until the update either
         * succeeds (and this process exits) or the update fails (and the
         * control leaves this scope).
         */
        APPLICATION->updateIsRunning(true);
        UpdateController update(this, APPLICATION->root(),
                                updateTask.updateFilesDir(),
                                updateTask.operations());
        update.installUpdates();
        APPLICATION->updateIsRunning(false);
    }
    else
    {
        CustomMessageBox::selectable(this, tr("Error"), updateTask.failReason(),
                                     QMessageBox::Warning)
            ->show();
    }
}

void MainWindow::runModalTask(Task* task)
{
    ProgressDialog loadDialog(this);
    loadDialog.setSkipButton(true, tr("Abort"));
    loadDialog.execWithTask(task);

    if (task->getState() == Task::State::Failed)
    {
        CustomMessageBox::selectable(this, tr("Error"), task->failReason(),
                                     QMessageBox::Critical)
            ->show();
    }
    else if (task->wasSuccessful())
    {
        QStringList warnings = task->warnings();
        if (warnings.count())
        {
            CustomMessageBox::selectable(
                this, tr("Warnings"), warnings.join('\n'), QMessageBox::Warning)
                ->show();
        }
    }
    else if (task->getState() == Task::State::AbortedByUser)
    {
        CustomMessageBox::selectable(
            this, tr("Task aborted"),
            tr("The task has been aborted by the user."),
            QMessageBox::Information)
            ->show();
    }

    qDebug() << "MainWindow::runModalTask: execWithTask exited properly";
}

void MainWindow::instanceFromInstanceTask(InstanceTask* rawTask)
{
    unique_qobject_ptr<Task> task(
        APPLICATION->instances()->wrapInstanceTask(rawTask));
    runModalTask(task.get());
}

void MainWindow::on_actionCopyInstance_triggered()
{
    if (!m_selectedInstance)
    {
        return;
    }
    auto inst = m_selectedInstance;

    CopyInstanceDialog copyInstDlg(inst, this);
    if (!copyInstDlg.exec())
    {
        return;
    }

    auto copyTask = new InstanceCopyTask(inst, copyInstDlg.shouldCopySaves(),
                                         copyInstDlg.shouldKeepPlaytime());
    copyTask->setName(copyInstDlg.instName());
    copyTask->setGroup(copyInstDlg.instGroup());
    copyTask->setIcon(copyInstDlg.iconKey());
    unique_qobject_ptr<Task> task(
        APPLICATION->instances()->wrapInstanceTask(copyTask));
    runModalTask(task.get());
}

void MainWindow::onInstanceUpdateFailed(QString reason)
{
    QString error = QString("Instance load failed: %1").arg(reason);
    CustomMessageBox::selectable(this, tr("Error"), error, QMessageBox::Warning)
        ->show();
}

void MainWindow::finalizeInstance(InstancePtr inst)
{
    view->updateGeometries();
    setSelectedInstanceById(inst->id());
    if (APPLICATION->accounts()->drmCheck())
    {
        ProgressDialog loadDialog(this);
        auto update = inst->createUpdateTask(Net::Mode::Online);
        connect(update.get(), &Task::failed, this,
                &MainWindow::onInstanceUpdateFailed);
        if (update)
        {
            loadDialog.setSkipButton(true, tr("Abort"));
            loadDialog.execWithTask(update.get());
        }
    }
    else
    {
        CustomMessageBox::selectable(
            this, tr("Error"),
            tr("The launcher cannot download Minecraft or update instances "
               "unless you have at least "
               "one account added.\nPlease add your Minecraft account."),
            QMessageBox::Warning)
            ->show();
    }
}

void MainWindow::addInstance(QString url)
{
    QString groupName;
    do
    {
        QObject* obj = sender();
        if (!obj)
        {
            break;
        }
        QAction* action = qobject_cast<QAction*>(obj);
        if (!action)
        {
            break;
        }
        auto map = action->data().toMap();
        if (!map.contains("group"))
        {
            break;
        }
        groupName = map["group"].toString();
    } while (0);

    if (groupName.isEmpty())
    {
        groupName = APPLICATION->settings()
                        ->get("LastUsedGroupForNewInstance")
                        .toString();
    }

    NewInstanceDialog newInstDlg(groupName, url, this);
    if (!newInstDlg.exec())
    {
        return;
    }

    APPLICATION->settings()->set("LastUsedGroupForNewInstance",
                                 newInstDlg.instGroup());

    InstanceTask* creationTask = newInstDlg.extractTask();
    if (creationTask)
    {
        instanceFromInstanceTask(creationTask);
    }
}

void MainWindow::on_actionAddInstance_triggered()
{
    addInstance();
}

void MainWindow::droppedURLs(QList<QUrl> urls)
{
    for (auto& url : urls)
    {
        if (url.isLocalFile())
        {
            addInstance(url.toLocalFile());
        }
        else
        {
            addInstance(url.toString());
        }
        // Only process one dropped file...
        break;
    }
}

void MainWindow::on_actionREDDIT_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.SUBREDDIT_URL));
}

void MainWindow::on_actionDISCORD_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.DISCORD_URL));
}

void MainWindow::on_actionChangeInstIcon_triggered()
{
    if (!m_selectedInstance)
    {
        return;
    }
    auto inst = m_selectedInstance;

    IconPickerDialog dlg(this);
    dlg.execWithSelection(inst->iconKey());
    if (dlg.result() == QDialog::Accepted)
    {
        inst->setIconKey(dlg.selectedIconKey);
        auto icon = APPLICATION->icons()->getIcon(dlg.selectedIconKey);
        ui->actionChangeInstIcon->setIcon(icon);
        ui->changeIconButton->setIcon(icon);
    }
}

void MainWindow::iconUpdated(QString icon)
{
    if (icon == m_currentInstIcon)
    {
        auto instIcon = APPLICATION->icons()->getIcon(m_currentInstIcon);
        ui->actionChangeInstIcon->setIcon(instIcon);
        ui->changeIconButton->setIcon(instIcon);
    }
}

void MainWindow::updateInstanceToolIcon(QString new_icon)
{
    m_currentInstIcon = new_icon;
    auto icon = APPLICATION->icons()->getIcon(m_currentInstIcon);
    ui->actionChangeInstIcon->setIcon(icon);
    ui->changeIconButton->setIcon(icon);
}

void MainWindow::setSelectedInstanceById(const QString& id)
{
    if (id.isNull())
    {
        return;
    }
    const QModelIndex index =
        APPLICATION->instances()->getInstanceIndexById(id);
    if (index.isValid())
    {
        QModelIndex selectionIndex = proxymodel->mapFromSource(index);
        view->selectionModel()->setCurrentIndex(
            selectionIndex, QItemSelectionModel::ClearAndSelect);
        updateStatusCenter();
    }
}

void MainWindow::on_actionChangeInstGroup_triggered()
{
    if (!m_selectedInstance)
    {
        return;
    }

    bool ok = false;
    InstanceId instId = m_selectedInstance->id();
    QString name(APPLICATION->instances()->getInstanceGroup(instId));
    auto groups = APPLICATION->instances()->getGroups();
    groups.insert(0, "");
    groups.sort(Qt::CaseInsensitive);
    int foo = groups.indexOf(name);

    name = QInputDialog::getItem(this, tr("Group name"),
                                 tr("Enter a new group name."), groups, foo,
                                 true, &ok);
    name = name.simplified();
    if (ok)
    {
        APPLICATION->instances()->setInstanceGroup(instId, name);
    }
}

void MainWindow::on_actionCreateShortcut_triggered()
{
    if (!m_selectedInstance)
    {
        return;
    }

    createDesktopShortcut(this, m_selectedInstance->name(),
                          { "--launch=" + m_selectedInstance->id() });
}

void MainWindow::deleteGroup()
{
    QObject* obj = sender();
    if (!obj)
    {
        return;
    }
    QAction* action = qobject_cast<QAction*>(obj);
    if (!action)
    {
        return;
    }
    auto map = action->data().toMap();
    if (!map.contains("group"))
    {
        return;
    }
    QString groupName = map["group"].toString();
    if (!groupName.isEmpty())
    {
        auto reply = CustomMessageBox::destructive(
            this, tr("Delete group"),
            tr("Are you sure you want to delete the group %1?").arg(groupName),
            tr("Supprimer"))
            ->exec();
        if (reply == QMessageBox::Yes)
        {
            APPLICATION->instances()->deleteGroup(groupName);
        }
    }
}

void MainWindow::undoTrashInstance()
{
    APPLICATION->instances()->undoTrashInstance();
}

void MainWindow::on_actionViewInstanceFolder_triggered()
{
    QString str = APPLICATION->settings()->get("InstanceDir").toString();
    DesktopServices::openPath(str);
}

void MainWindow::refreshInstances()
{
    APPLICATION->instances()->loadList();
    recomputeInstanceSizes();
    refillInstanceLoaderFilter();
    updateInstanceEmptyState();
}

void MainWindow::syncInstanceSortCombo()
{
    // Source unique : le reglage InstSortMode (ecrit aussi par LauncherPage).
    const QString sortMode =
        APPLICATION->settings()->get("InstSortMode").toString();
    const int index = ui->instanceSortCombo->findData(sortMode);
    ui->instanceSortCombo->blockSignals(true);
    ui->instanceSortCombo->setCurrentIndex(index >= 0 ? index : 0);
    ui->instanceSortCombo->blockSignals(false);
}

void MainWindow::refillInstanceLoaderFilter()
{
    auto* model = APPLICATION->instances().get();
    QList<InstanceQuery::Entry> entries;
    for (int row = 0; row < model->rowCount(); ++row)
    {
        QModelIndex index = model->index(row, 0);
        InstanceQuery::Entry entry;
        entry.id = index.data(InstanceList::InstanceIDRole).toString();
        entry.name = index.data().toString();
        entry.group = index.data(InstanceList::GroupRole).toString();
        auto instance = static_cast<BaseInstance*>(
            index.data(InstanceList::InstancePointerRole).value<void*>());
        entry.loader = instance ? InstanceMeta::loaderLabel(instance)
                                : QString();
        entries.append(entry);
    }

    // Un item par chargeur reel : jamais de libelle compose « A + B ».
    QStringList loaders;
    const auto labels = InstanceQuery::availableLoaders(entries);
    for (const QString& label : labels)
    {
        const QStringList parts =
            label.split(QStringLiteral(" + "), Qt::SkipEmptyParts);
        for (const QString& part : parts)
        {
            bool seen = false;
            for (const QString& existing : std::as_const(loaders))
            {
                if (existing.compare(part, Qt::CaseInsensitive) == 0)
                {
                    seen = true;
                    break;
                }
            }
            if (!seen)
            {
                loaders.append(part);
            }
        }
    }

    const QString current = ui->instanceLoaderCombo->currentData().toString();
    ui->instanceLoaderCombo->blockSignals(true);
    ui->instanceLoaderCombo->clear();
    ui->instanceLoaderCombo->addItem(
        QApplication::translate("MainWindow", "Tous"), QString());
    for (const QString& loader : std::as_const(loaders))
    {
        ui->instanceLoaderCombo->addItem(
            InstanceMeta::loaderDisplayName(loader), loader);
    }
    const int restore = ui->instanceLoaderCombo->findData(current);
    ui->instanceLoaderCombo->setCurrentIndex(restore >= 0 ? restore : 0);
    ui->instanceLoaderCombo->blockSignals(false);
    if (restore < 0 && !current.isEmpty())
    {
        // Le chargeur filtre a disparu : on retombe sur « Tous ».
        proxymodel->setLoaderFilter(QString());
    }
}

void MainWindow::recomputeInstanceSizes()
{
    auto* model = APPLICATION->instances().get();
    QList<QPair<QString, QString>> targets;
    QList<BaseInstance*> instances;
    for (int row = 0; row < model->rowCount(); ++row)
    {
        QModelIndex index = model->index(row, 0);
        auto instance = static_cast<BaseInstance*>(
            index.data(InstanceList::InstancePointerRole).value<void*>());
        if (instance)
        {
            instances.append(instance);
            targets.append(
                qMakePair(instance->id(), instance->instanceRoot()));
        }
    }
    // Profils composants : une passe hors paint, puis lecture en cache.
    InstanceMeta::warmProfiles(instances);

    // Parsage du disque hors du thread UI (R4) : le tri Taille applique les
    // valeurs quand elles arrivent.
    auto future = QtConcurrent::run([targets]() {
        QHash<QString, qint64> sizes;
        for (const auto& target : targets)
        {
            sizes.insert(target.first,
                         InstanceMeta::directorySize(target.second));
        }
        return sizes;
    });
    future.then(this, [this](QHash<QString, qint64> sizes) {
        if (proxymodel)
        {
            proxymodel->setSizes(sizes);
        }
    });
}

void MainWindow::updateInstanceEmptyState()
{
    if (!ui->instanceEmpty || !proxymodel)
    {
        return;
    }
    const bool hasRows = proxymodel->rowCount() > 0;
    view->setVisible(hasRows);
    ui->instanceEmpty->setVisible(!hasRows);
    if (hasRows)
    {
        return;
    }

    const bool filtered =
        !ui->instanceSearch->text().trimmed().isEmpty() ||
        !ui->instanceLoaderCombo->currentData().toString().isEmpty();
    if (filtered)
    {
        ui->instanceEmpty->setIcon(
            APPLICATION->getThemedIcon(QStringLiteral("magnifyingglass")));
        ui->instanceEmpty->setTitle(
            QApplication::translate("MainWindow", "Aucun résultat"));
        ui->instanceEmpty->setSubtitle(QApplication::translate(
            "MainWindow", "Aucune instance ne correspond à votre recherche."));
        ui->instanceEmptyCreate->setVisible(false);
        ui->instanceEmptyImport->setVisible(false);
    }
    else
    {
        ui->instanceEmpty->setIcon(
            APPLICATION->getThemedIcon(QStringLiteral("instances")));
        ui->instanceEmpty->setTitle(
            QApplication::translate("MainWindow", "Aucune instance"));
        ui->instanceEmpty->setSubtitle(QApplication::translate(
            "MainWindow",
            "Créez votre première instance ou importez un paquet."));
        ui->instanceEmptyCreate->setVisible(true);
        ui->instanceEmptyImport->setVisible(true);
    }
}

void MainWindow::on_actionViewCentralModsFolder_triggered()
{
    DesktopServices::openPath(
        APPLICATION->settings()->get("CentralModsDir").toString(), true);
}

void MainWindow::on_actionConfig_Folder_triggered()
{
    if (m_selectedInstance)
    {
        QString str = m_selectedInstance->instanceConfigFolder();
        DesktopServices::openPath(QDir(str).absolutePath());
    }
}

void MainWindow::checkForUpdates()
{
    if (BuildConfig.UPDATER_ENABLED)
    {
        auto updater = APPLICATION->updateChecker();
        updater->checkForUpdate(
            APPLICATION->settings()->get("UpdateChannel").toString(), true);
    }
    else
    {
        qWarning() << "Updater not set up. Cannot check for updates.";
    }
}

void MainWindow::on_actionSettings_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "global-settings");
}

void MainWindow::globalSettingsClosed()
{
    // FIXME: quick HACK to make this work. improve, optimize.
    APPLICATION->instances()->loadList();
    proxymodel->invalidate();
    proxymodel->sort(0);
    // Le reglage InstSortMode peut avoir change : resynchronise la combo.
    syncInstanceSortCombo();
    refillInstanceLoaderFilter();
    updateMainToolBar();
    updateToolsMenu();
    updateStatusCenter();
    // This needs to be done to prevent UI elements disappearing in the event
    // the config is changed but PolyMC exits abnormally, causing the window
    // state to never be saved:
    APPLICATION->settings()->set("MainWindowState", saveState().toBase64());
    update();
}

void MainWindow::on_actionEditInstNotes_triggered()
{
    APPLICATION->showInstanceWindow(m_selectedInstance, "notes");
}

void MainWindow::on_actionWorlds_triggered()
{
    APPLICATION->showInstanceWindow(m_selectedInstance, "worlds");
}

void MainWindow::on_actionMods_triggered()
{
    APPLICATION->showInstanceWindow(m_selectedInstance, "mods");
}

void MainWindow::on_actionEditInstance_triggered()
{
    APPLICATION->showInstanceWindow(m_selectedInstance);
}

void MainWindow::on_actionScreenshots_triggered()
{
    APPLICATION->showInstanceWindow(m_selectedInstance, "screenshots");
}

void MainWindow::on_actionManageAccounts_triggered()
{
    showSection(AnyMCSidebar::Accounts);
}

void MainWindow::on_actionReportBug_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.BUG_TRACKER_URL));
}

void MainWindow::on_actionOpenWiki_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.HELP_URL.arg("")));
}

void MainWindow::on_actionAbout_triggered()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::on_actionDeleteInstance_triggered()
{
    if (!m_selectedInstance)
    {
        return;
    }

    auto inst = m_selectedInstance;
    auto id = inst->id();

    auto response = CustomMessageBox::destructive(
                        this, tr("CAREFUL!"),
                        tr("Attention : suppression de %1\nCette instance sera "
                           "mise à la corbeille.\nVous pourrez la restaurer "
                           "depuis la corbeille système.\n\nÊtes-vous sûr ?")
                            .arg(inst->name()),
                        tr("Supprimer"))
                        ->exec();
    if (response == QMessageBox::Yes)
    {
        if (!APPLICATION->instances()->trashInstance(id))
        {
            response = CustomMessageBox::destructive(
                           this, tr("CAREFUL!"),
                           tr("Attention : suppression de %1\nAucune corbeille "
                              "système disponible.\nL'instance va maintenant être "
                              "supprimée. Cette action est DÉFINITIVE.\n\n"
                              "Êtes-vous sûr ?")
                               .arg(inst->name()),
                           tr("Supprimer"))
                           ->exec();
            if (response == QMessageBox::Yes)
            {
                APPLICATION->instances()->deleteInstance(id);
            }
        }
    }
}

void MainWindow::on_actionExportInstance_triggered()
{
    if (m_selectedInstance)
    {
        ExportInstanceDialog dlg(m_selectedInstance, this);
        dlg.exec();
    }
}

void MainWindow::on_actionRenameInstance_triggered()
{
    if (m_selectedInstance)
    {
        view->edit(view->currentIndex());
    }
}

void MainWindow::on_actionViewSelectedInstFolder_triggered()
{
    if (m_selectedInstance)
    {
        QString str = m_selectedInstance->instanceRoot();
        DesktopServices::openPath(QDir(str).absolutePath());
    }
}

void MainWindow::on_actionViewSelectedMCFolder_triggered()
{
    if (m_selectedInstance)
    {
        QString str = m_selectedInstance->gameRoot();
        if (!FS::ensureFilePathExists(str))
        {
            // TODO: report error
            return;
        }
        DesktopServices::openPath(QDir(str).absolutePath());
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (!closeInstancePage())
    {
        event->ignore();
        return;
    }
    // Save the window state and geometry.
    APPLICATION->settings()->set("MainWindowState", saveState().toBase64());
    APPLICATION->settings()->set("MainWindowGeometry",
                                 saveGeometry().toBase64());
    event->accept();
    emit isClosing();
}

void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    if (m_entered)
    {
        return;
    }
    m_entered = true;
    // Ouverture : le rail vient de la gauche, la barre de jeu du bas.
    QTimer::singleShot(0, this, [this]() {
        Motion::slideFrom(ui->sidebarWidget, QPoint(-110, 0), 700);
        Motion::slideFrom(ui->playCard, QPoint(0, 120), 850);
    });
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if ((event->oldSize().width() < 1000) != (width() < 1000))
    {
        refreshHome();
    }
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
    {
        retranslateUi();
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::instanceActivated(QModelIndex index)
{
    if (!index.isValid())
    {
        return;
    }
    QString id = index.data(InstanceList::InstanceIDRole).toString();
    InstancePtr inst = APPLICATION->instances()->getInstanceById(id);
    if (!inst)
    {
        return;
    }

    activateInstance(inst);
}

void MainWindow::on_actionLaunchInstance_triggered()
{
    if (m_selectedInstance && !m_selectedInstance->isRunning())
    {
        APPLICATION->launch(m_selectedInstance);
    }
}

void MainWindow::activateInstance(InstancePtr instance)
{
    APPLICATION->launch(instance);
}

void MainWindow::on_actionLaunchInstanceOffline_triggered()
{
    if (m_selectedInstance)
    {
        APPLICATION->launch(m_selectedInstance, false);
    }
}

void MainWindow::on_actionLaunchInstanceDemo_triggered()
{
    if (m_selectedInstance)
    {
        APPLICATION->launch(m_selectedInstance, false, true);
    }
}

void MainWindow::on_actionKillInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->isRunning())
    {
        APPLICATION->kill(m_selectedInstance);
    }
}

void MainWindow::on_actionPauseInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->canSuspend() &&
        !m_selectedInstance->isSuspended())
    {
        auto launchTask = m_selectedInstance->getLaunchTask();
        if (launchTask)
        {
            launchTask->suspend();
        }
    }
}

void MainWindow::on_actionResumeInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->isSuspended())
    {
        auto launchTask = m_selectedInstance->getLaunchTask();
        if (launchTask)
        {
            launchTask->resume();
        }
    }
}

void MainWindow::taskEnd()
{
    QObject* sender = QObject::sender();
    if (sender == m_versionLoadTask)
    {
        m_versionLoadTask = NULL;
    }

    sender->deleteLater();
}

void MainWindow::startTask(Task* task, const QString& title)
{
    connect(task, &Task::succeeded, this, &MainWindow::taskEnd);
    connect(task, &Task::failed, this, &MainWindow::taskEnd);
    if (m_taskFeedback)
    {
        QString label = title;
        if (label.isEmpty())
        {
            label = task->objectName();
        }
        if (label.isEmpty())
        {
            // describe() est prive dans Task : le nom de classe complet
            // (metaObject) suffit comme libelle de repli affichable.
            label = QString::fromLatin1(task->metaObject()->className());
        }
        // Le suivi pilote l indicateur de taches (popover) et les toasts.
        m_taskFeedback->track(task, label);
    }
    task->start();
}

void MainWindow::instanceChanged(const QModelIndex& current,
                                 const QModelIndex& /*previous*/)
{
    if (!current.isValid())
    {
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
    if (m_selectedInstance)
    {
        disconnect(m_selectedInstance.get(),
                   &BaseInstance::runningStatusChanged, this,
                   &MainWindow::refreshCurrentInstance);
        disconnect(m_selectedInstance.get(),
                   &BaseInstance::suspendStatusChanged, this, nullptr);
    }
    QString id = current.data(InstanceList::InstanceIDRole).toString();
    m_selectedInstance = APPLICATION->instances()->getInstanceById(id);
    if (ui->playCard)
    {
        ui->playCard->setInstance(m_selectedInstance.get());
    }
    if (m_selectedInstance)
    {
        ui->instanceToolBar->setEnabled(true);
        ui->setInstanceActionsEnabled(true);
        ui->actionLaunchInstance->setEnabled(m_selectedInstance->canLaunch());
        ui->actionLaunchInstanceOffline->setEnabled(
            m_selectedInstance->canLaunch());
        ui->actionLaunchInstanceDemo->setEnabled(
            m_selectedInstance->canLaunch());

        // Disable demo-mode if not available.
        auto instance =
            dynamic_cast<MinecraftInstance*>(m_selectedInstance.get());
        if (instance)
        {
            ui->actionLaunchInstanceDemo->setEnabled(instance->supportsDemo());
        }

        ui->actionKillInstance->setEnabled(m_selectedInstance->isRunning());
        ui->actionPauseInstance->setEnabled(m_selectedInstance->canSuspend() &&
                                            !m_selectedInstance->isSuspended());
        ui->actionPauseInstance->setVisible(!m_selectedInstance->isSuspended());
        ui->actionResumeInstance->setEnabled(m_selectedInstance->isSuspended());
        ui->actionResumeInstance->setVisible(m_selectedInstance->isSuspended());
        ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
        ui->renameButton->setText(m_selectedInstance->name());
        updateStatusCenter();
        updateInstanceToolIcon(m_selectedInstance->iconKey());

        updateToolsMenu();

        APPLICATION->settings()->set("SelectedInstance",
                                     m_selectedInstance->id());

        connect(m_selectedInstance.get(), &BaseInstance::runningStatusChanged,
                this, &MainWindow::refreshCurrentInstance);
        connect(m_selectedInstance.get(), &BaseInstance::suspendStatusChanged,
                this, &MainWindow::onSuspendStatusChanged);
    }
    else
    {
        ui->instanceToolBar->setEnabled(false);
        ui->setInstanceActionsEnabled(false);
        ui->actionLaunchInstance->setEnabled(false);
        ui->actionLaunchInstanceOffline->setEnabled(false);
        ui->actionLaunchInstanceDemo->setEnabled(false);
        ui->actionKillInstance->setEnabled(false);
        ui->actionPauseInstance->setEnabled(false);
        ui->actionPauseInstance->setVisible(true);
        ui->actionResumeInstance->setEnabled(false);
        ui->actionResumeInstance->setVisible(false);
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
}

void MainWindow::onSuspendStatusChanged()
{
    refreshCurrentInstance(true);
}

void MainWindow::instanceSelectRequest(QString id)
{
    // Un modpack installe depuis Decouvrir se retrouve dans Jouer.
    if (ui->sectionStack->currentIndex() == int(AnyMCSidebar::Discover))
    {
        showSection(AnyMCSidebar::Home);
    }
    setSelectedInstanceById(id);
}

void MainWindow::instanceDataChanged(const QModelIndex& topLeft,
                                     const QModelIndex& bottomRight)
{
    auto current = view->selectionModel()->currentIndex();
    QItemSelection test(topLeft, bottomRight);
    if (test.contains(current))
    {
        instanceChanged(current, current);
    }
}

void MainWindow::createMoreMenu()
{
    // Les actions de l'ancienne barre du haut : rien n'est perdu.
    auto* menu = new QMenu(ui->moreButton);
    menu->addAction(APPLICATION->getThemedIcon("telecharger"),
                    tr("Importer un pack..."), this,
                    [this]() { addInstance(); });
    menu->addAction(APPLICATION->getThemedIcon("actualiser"),
                    tr("Actualiser la liste"), this,
                    &MainWindow::refreshInstances);
    menu->addAction(ui->actionUndoTrashInstance);
    menu->addSeparator();
    menu->addMenu(tr("Dossiers"))->addActions(ui->foldersMenu->actions());
    menu->addMenu(tr("Aide"))->addActions(ui->helpMenu->actions());
    ui->moreButton->setMenu(menu);
}

void MainWindow::showDiscover(const InstancePtr& instance, int type)
{
    ui->discoverPage->openFor(instance, ModAPI::ResourceType(type));
    showSection(AnyMCSidebar::Discover);
}

void MainWindow::showSection(int section)
{
    const auto target = AnyMCSidebar::Section(section);
    ui->sidebarWidget->setCurrentSection(target);
    emit ui->sidebarWidget->sectionSelected(target);
}

QWidget* MainWindow::instancePageParent() const
{
    return ui->sectionStack;
}

void MainWindow::showInstancePage(InstanceWindow* page)
{
    if (m_instancePage != page)
    {
        // Les reglages s'enregistrent en quittant leur page, comme par le rail.
        if (ui->sectionStack->currentIndex() == int(AnyMCSidebar::Settings) &&
            ui->settingsPages)
        {
            ui->settingsPages->prepareToClose();
        }
        m_instancePage = page;
        ui->sectionStack->addWidget(page);
        connect(page, &InstanceWindow::backRequested, this,
                [this]() { showSection(AnyMCSidebar::Home); });
        connect(page, &InstanceWindow::isClosing, this, [this, page]() {
            m_instancePage = nullptr;
            if (ui->sectionStack->currentWidget() == page)
            {
                ui->sectionStack->setCurrentIndex(int(AnyMCSidebar::Home));
                refreshHome();
            }
        });
    }
    // L'instance appartient a Jouer : le rail le montre.
    ui->sidebarWidget->setCurrentSection(AnyMCSidebar::Home);
    animateSectionChange(ui->sectionStack->indexOf(page));
}

bool MainWindow::closeInstancePage()
{
    return !m_instancePage || m_instancePage->close();
}

void MainWindow::installModpack(const QString& iconName,
                                const QString& iconFile, InstanceTask* task)
{
    if (!iconFile.isEmpty())
    {
        // Les icones WebP de Modrinth passent en PNG, lisible partout.
        QTemporaryDir dir;
        const QString png = dir.filePath(QStringLiteral("icon.png"));
        const QImage image = decodeImageFile(iconFile);
        if (!image.isNull() && image.save(png))
        {
            APPLICATION->icons()->installIcon(png, iconName);
            task->setIcon(iconName);
        }
    }
    instanceFromInstanceTask(task);
}

void MainWindow::animateSectionChange(int index)
{
    if (!ui->sectionStack)
    {
        return;
    }
    if (ui->m_transition)
    {
        ui->m_transition->switchTo(index);
    }
    else
    {
        ui->sectionStack->setCurrentIndex(index);
    }
    // Le rendu de la page fraichement montree doit etre redemande : sans
    // cela, le contenu ajoute avant son premier affichage (cartes du
    // catalogue) peut rester non peint.
    QTimer::singleShot(50, this, [this]() {
        if (auto* page = ui->sectionStack->currentWidget())
        {
            page->update();
            const auto children = page->findChildren<QWidget*>();
            for (auto* child : children)
            {
                child->update();
            }
        }
    });
}

// Page Jouer : titre, cartes « Reprendre », visibilite des blocs.
void MainWindow::scanRecentPlaces()
{
    // refreshHome est appele en rafale ; la fin d'une lecture le rappelle.
    if (m_recentScan.isRunning() ||
        (m_recentScanAge.isValid() && m_recentScanAge.elapsed() < 5000))
    {
        return;
    }
    m_recentScanAge.start();
    QList<RecentPlacesSource> sources;
    const auto instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i)
    {
        const auto inst = instances->at(i);
        if (inst && inst->lastLaunch() > 0)
        {
            sources.append(
                { inst->id(), inst->gameRoot(),
                  Version(InstanceMeta::versionLabel(inst.get())) >=
                      Version("1.20") });
        }
    }
    m_recentScan.setFuture(QtConcurrent::run(findRecentPlaces, sources, 3));
}

void MainWindow::refreshHome()
{
    if (!ui->homeRecentsRow)
    {
        return;
    }
    if (m_selectedInstance)
    {
        ui->playCard->setInstance(m_selectedInstance.get());
    }
    auto instances = APPLICATION->instances();
    const bool hasInstances = instances->count() > 0;
    ui->playCard->setVisible(hasInstances);
    ui->homeInstancesTitle->setVisible(hasInstances);
    ui->instanceToolbarRow->setVisible(hasInstances);

    // Une fenetre etroite tronquerait les noms : deux cartes suffisent.
    const int shown = width() < 1000 ? 2 : 3;
    scanRecentPlaces();
    // Recents : les derniers mondes et serveurs, puis les instances lancees
    // qui n'en ont aucun.
    QList<RecentPlace> recent;
    QSet<QString> covered;
    for (const auto& place : std::as_const(m_recentPlaces))
    {
        if (instances->getInstanceById(place.instanceId))
        {
            recent << place;
            covered.insert(place.instanceId);
        }
    }
    for (int i = 0; i < instances->count(); ++i)
    {
        const auto inst = instances->at(i);
        if (inst && inst->lastLaunch() > 0 && !covered.contains(inst->id()))
        {
            recent.append({ inst->id(), {}, {}, inst->name(), {},
                            QDateTime::fromMSecsSinceEpoch(
                                inst->lastLaunch()) });
        }
    }
    std::stable_sort(recent.begin(), recent.end(),
                     [](const RecentPlace& a, const RecentPlace& b) {
                         return a.played > b.played;
                     });
    recent = recent.mid(0, 3);

    while (ui->homeRecentsRow->count() > 0)
    {
        auto* item = ui->homeRecentsRow->takeAt(0);
        if (auto* widget = item->widget())
        {
            widget->deleteLater();
        }
        delete item;
    }
    ui->homeRecents->setVisible(!recent.isEmpty());
    ui->homeTitle->setText(recent.isEmpty() ? tr("Jouer") : tr("Reprendre"));
    ui->homeSubtitle->setText(!hasInstances ? tr("Ta première partie commence ici.")
                              : recent.isEmpty()
                                  ? tr("Choisis une instance et lance-la.")
                                  : tr("Un clic, et tu es dans la partie."));

    for (int i = 0; i < shown; ++i)
    {
        // La derniere partie prend plus de place ; une place vide reste vide.
        const int stretch = i == 0 ? 3 : 2;
        if (i >= recent.size())
        {
            ui->homeRecentsRow->addStretch(stretch);
            continue;
        }
        const auto place = recent.at(i);
        const auto inst = instances->getInstanceById(place.instanceId);
        auto* button = new QPushButton(ui->homeRecents);
        button->setObjectName(QStringLiteral("recentCard"));
        // Expanding : la carte occupe la place libre de la rangee au lieu de
        // rester ecrasee sur son sizeHint (le wordWrap l etait reduit a la
        // largeur d un mot, le texte etait coupe).
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        // QPushButton n'interprete pas le HTML : contenu via QLabel riche.
        auto* row = new QHBoxLayout(button);
        row->setContentsMargins(16, 12, 16, 12);
        row->setSpacing(12);
        // Hauteur : min-height de #recentCard (le sizeHint d un QPushButton
        // ignore son layout interne).
        button->setCursor(Qt::PointingHandCursor);
        auto* iconLabel = new QLabel(button);
        iconLabel->setPixmap(
            place.icon.isNull()
                ? APPLICATION->icons()->getIcon(inst->iconKey()).pixmap(40, 40)
                : QPixmap::fromImage(place.icon.scaled(
                      QSize(40, 40) * devicePixelRatioF(), Qt::KeepAspectRatio,
                      Qt::SmoothTransformation)));
        iconLabel->setScaledContents(!place.icon.isNull());
        iconLabel->setFixedSize(40, 40);
        iconLabel->setAlignment(Qt::AlignCenter);
        auto* textColumn = new QVBoxLayout();
        textColumn->setSpacing(2);
        auto* nameLabel = new ElidedLabel(button);
        nameLabel->setObjectName(QStringLiteral("recentName"));
        nameLabel->setFullText(place.name);
        auto* metaLabel = new ElidedLabel(button);
        metaLabel->setObjectName(QStringLiteral("recentMeta"));
        metaLabel->setFullText(
            inst->isRunning() ? tr("Partie en cours")
            : place.world.isEmpty() && place.server.isEmpty()
                ? InstanceMeta::lastLaunchStamp(inst.get())
                : tr("%1 · %2").arg(place.world.isEmpty() ? tr("Serveur")
                                                          : tr("Monde"),
                                    inst->name()));
        textColumn->addStretch(1);
        textColumn->addWidget(nameLabel);
        textColumn->addWidget(metaLabel);
        textColumn->addStretch(1);
        button->setAccessibleName(tr("Lancer %1").arg(place.name));
        button->setToolTip(
            QLocale().toString(place.played, QLocale::ShortFormat));
        row->addWidget(iconLabel);
        row->addLayout(textColumn, 1);
        auto* go = new QLabel(button);
        go->setObjectName(QStringLiteral("recentGo"));
        go->setProperty("first", i == 0);
        go->setFixedSize(38, 38);
        go->setAlignment(Qt::AlignCenter);
        go->setPixmap(QIcon(i == 0 ? QStringLiteral(":/icons/anymc/scalable/ui-play-on-accent.svg")
                                   : QStringLiteral(":/icons/anymc/scalable/ui-play-accent.svg"))
                          .pixmap(QSize(18, 18), devicePixelRatioF()));
        row->addWidget(go);
        // Un clic lance (ou ouvre la console si la partie tourne deja).
        connect(button, &QPushButton::clicked, this, [this, place]() {
            setSelectedInstanceById(place.instanceId);
            const auto instance =
                APPLICATION->instances()->getInstanceById(place.instanceId);
            if (!instance)
            {
                return;
            }
            if (instance->isRunning() ||
                (place.world.isEmpty() && place.server.isEmpty()))
            {
                activateInstance(instance);
                return;
            }
            APPLICATION->launch(
                instance, true, false, nullptr,
                std::make_shared<MinecraftServerTarget>(
                    place.world.isEmpty()
                        ? MinecraftServerTarget::parse(place.server)
                        : MinecraftServerTarget::forWorld(place.world)));
        });
        ui->homeRecentsRow->addWidget(button, stretch);
    }
}

void MainWindow::refreshAccountCards()
{ if (!ui->accountGrid || !ui->accountsEmpty || !ui->accountsScroll)
    {
        return;
    }
    const auto accounts = APPLICATION->accounts();

    // Mise a jour sur place : memes comptes dans le meme ordre -> rafraichir
    // badge Actif / statut / boutons sans reconstruire les cartes.
    // Zero compte : on passe toujours par la reconstruction, sinon 0 carte ==
    // 0 compte et l'etat vide ne s'affichait jamais.
    if (accounts->count() > 0 && ui->m_accountCards.size() == accounts->count())
    {
        bool same = true;
        for (int i = 0; i < accounts->count(); ++i)
        {
            if (ui->m_accountCards[i]->account().get() != accounts->at(i).get())
            {
                same = false;
                break;
            }
        }
        if (same)
        {
            for (auto* card : ui->m_accountCards)
            {
                card->refresh();
            }
            return;
        }
    }

    // Reconstruction : retrait sans destruction immediate (deleteLater) pour
    // ne pas supprimer l emetteur pendant l execution de son slot (cas
    // Supprimer -> listChanged synchrone).
    while (auto item = ui->accountGrid->takeAt(0))
    {
        if (auto* widget = item->widget())
        {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
    ui->m_accountCards.clear();

    const bool isEmpty = accounts->count() == 0;
    ui->accountsScroll->setVisible(!isEmpty);
    ui->accountsEmpty->setVisible(isEmpty);
    if (isEmpty)
    {
        ui->accountsEmpty->setIcon(APPLICATION->getThemedIcon(QStringLiteral("noaccount")));
        ui->accountsEmpty->setTitle(tr("Aucun compte"));
        ui->accountsEmpty->setSubtitle(tr("Ajoutez un compte Microsoft ou hors ligne pour lancer Minecraft."));
        return;
    }

    for (int i = 0; i < accounts->count(); ++i)
    {
        const auto account = accounts->at(i);
        auto* card = new AccountCard(account, ui->accountGrid->parentWidget());
        connect(card, &AccountCard::activateRequested, this, [account]() {
            APPLICATION->accounts()->setDefaultAccount(account);
        });
        connect(card, &AccountCard::editRequested, this, [this]() {
            // Modification : ecran de gestion existant (page Comptes des
            // reglages) — il n y a pas d editeur de compte dans le backend.
            APPLICATION->ShowGlobalSettings(this, "accounts");
        });
        connect(card, &AccountCard::removeRequested, this, [this, account]() {
            const auto response = CustomMessageBox::destructive(
                                      this, tr("Supprimer le compte ?"),
                                      tr("Le compte %1 sera retiré du lanceur.\n\nÊtes-vous sûr ?").arg(account->profileName()),
                                      tr("Supprimer"))
                                      ->exec();
            if (response != QMessageBox::Yes)
            {
                return;
            }
            const auto list = APPLICATION->accounts();
            for (int row = 0; row < list->count(); ++row)
            {
                if (list->at(row).get() == account.get())
                {
                    list->removeAccount(list->index(row, 0));
                    break;
                }
            }
        });
        ui->accountGrid->addWidget(card, i / 3, i % 3);
        ui->m_accountCards.append(card);
    }
}

void MainWindow::selectionBad()
{
    // start by reseting everything...
    m_selectedInstance = nullptr;
    if (ui->playCard)
    {
        ui->playCard->setInstance(nullptr);
    }

    ui->instanceToolBar->setEnabled(false);
    ui->setInstanceActionsEnabled(false);
    updateToolsMenu();
    ui->renameButton->setText(tr("Rename Instance"));
    updateInstanceToolIcon("grass");

    // ...and then see if we can enable the previously selected instance
    setSelectedInstanceById(
        APPLICATION->settings()->get("SelectedInstance").toString());
}

void MainWindow::checkInstancePathForProblems()
{
    QString instanceFolder =
        APPLICATION->settings()->get("InstanceDir").toString();
    if (FS::checkProblemticPathJava(QDir(instanceFolder)))
    {
        QMessageBox warning(this);
        warning.setText(
            tr("Your instance folder contains \'!\' and this is known to cause "
               "Java problems!"));
        warning.setInformativeText(
            tr("You have now two options: <br/>"
               " - change the instance folder in the settings <br/>"
               " - move this installation of %1 to a different folder")
                .arg(BuildConfig.LAUNCHER_NAME));
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
    auto tempFolderText =
        tr("This is a problem: <br/>"
           " - The launcher will likely be deleted without warning by the "
           "operating system <br/>"
           " - close the launcher now and extract it to a real location, not a "
           "temporary folder");
    QString pathfoldername = QDir(instanceFolder).absolutePath();
    if (pathfoldername.contains("Rar$", Qt::CaseInsensitive))
    {
        QMessageBox warning(this);
        warning.setText(
            tr("Your instance folder contains \'Rar$\' - that means you "
               "haven't extracted the launcher archive!"));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
    else if (pathfoldername.startsWith(QDir::tempPath()) ||
             pathfoldername.contains("/TempState/"))
    {
        QMessageBox warning(this);
        warning.setText(
            tr("Your instance folder is in a temporary folder: \'%1\'!")
                .arg(QDir::tempPath()));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
}

void MainWindow::updateStatusCenter()
{
    ui->homePlaytime->setVisible(
        APPLICATION->settings()->get("ShowGlobalGameTime").toBool());

    int timePlayed = APPLICATION->instances()->getTotalPlayTime();
    if (timePlayed > 0)
    {
        ui->homePlaytime->setText(
            tr("%1 de jeu").arg(Time::prettifyDuration(timePlayed)));
    }
}

void MainWindow::refreshCurrentInstance(bool /*running*/)
{
    auto current = view->selectionModel()->currentIndex();
    instanceChanged(current, current);
    // Accueil : dernier lancement / recents apres un lancement (spec 5.1).
    refreshHome();
}

#include "moc_MainWindow.cpp"
