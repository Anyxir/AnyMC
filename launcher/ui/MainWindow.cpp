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
#include <QDate>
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
#include <QStatusBar>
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
#include "ui/widgets/ElidedLabel.h"
#include "ui/widgets/EmptyState.h"
#include "ui/widgets/PackCard.h"
#include "ui/widgets/AnyMCToast.h"
#include "tasks/TaskFeedbackModel.h"
#include "ui/widgets/TaskIndicator.h"
#include "ui/widgets/SectionTransition.h"
#include "ui/widgets/AnimatedButton.h"
#include "anypacks/PackIndex.h"
#include "anypacks/PackInstallState.h"
#include "anypacks/AnyMCPackInstallTask.h"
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

#if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
// For .lnk creation
#include <windows.h>
#include <shobjidl.h>

// https://stackoverflow.com/a/63443879
HRESULT createLink(const LPCWSTR& target, const LPCWSTR& shortcut_path,
                   const LPCWSTR& description, const LPCWSTR& arguments)
{
    HRESULT hres;
    IShellLinkW* psl;

    hres = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                            IID_PPV_ARGS(&psl));
    if (SUCCEEDED(hres))
    {
        IPersistFile* ppf;
        psl->SetPath(target);
        psl->SetArguments(arguments);
        psl->SetDescription(description);

        hres = psl->QueryInterface(IID_PPV_ARGS(&ppf));
        if (SUCCEEDED(hres))
        {
            hres = ppf->Save(shortcut_path, TRUE);
            ppf->Release();
        }
        psl->Release();
    }
    return hres;
}

#endif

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
    TranslatedAction actionCAT;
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
    QStatusBar* statusBar = nullptr;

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
    // Accueil (spec 5.1)
    QLabel* homeWelcome = nullptr;
    QLabel* homeDate = nullptr;
    QWidget* homeRecents = nullptr;
    QHBoxLayout* homeRecentsRow = nullptr;
    QWidget* homeShortcuts = nullptr;
    class EmptyState* homeEmpty = nullptr;
    QPushButton* homeEmptyLink = nullptr;
    QScrollArea* packScroll = nullptr;
    QWidget* packContainer = nullptr;
    class QGridLayout* packGrid = nullptr;
    QWidget* featuredBlock = nullptr;
    class QVBoxLayout* featuredLayout = nullptr;
    class QLineEdit* packSearch = nullptr;
    QComboBox* packFilterVersion = nullptr;
    QComboBox* packFilterLoader = nullptr;
    QComboBox* packFilterType = nullptr;
    class EmptyState* packEmpty = nullptr;
    QLabel* m_packStatus = nullptr;
    QVector<class PackCard*> m_packCards;
    QPushButton* reloadPacksButton = nullptr;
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

        actionCAT = TranslatedAction(MainWindow);
        actionCAT->setObjectName(QStringLiteral("actionCAT"));
        actionCAT->setCheckable(true);
        actionCAT->setIcon(APPLICATION->getThemedIcon("cat"));
        actionCAT.setTextId(QT_TRANSLATE_NOOP("MainWindow", "&Meow"));
        actionCAT.setTooltipId(
            QT_TRANSLATE_NOOP("MainWindow", "It's a fluffy kitty :3"));
        actionCAT->setPriority(QAction::LowPriority);
        actionCAT->setVisible(
            APPLICATION->settings()->get("ShowCatButton").toBool());
        all_actions.append(&actionCAT);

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

        mainToolBar->addSeparator();

        mainToolBar->addAction(actionCAT);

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
        viewMenu->addAction(actionCAT);
        viewMenu->addSeparator();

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

    void createStatusBar(QMainWindow* MainWindow)
    {
        statusBar = new QStatusBar(MainWindow);
        statusBar->setObjectName(QStringLiteral("statusBar"));
        MainWindow->setStatusBar(statusBar);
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
            QT_TRANSLATE_NOOP("MainWindow", "Create desktop shortcut"));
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
        centralLayout->setSpacing(16);
        centralLayout->setObjectName(QStringLiteral("centralLayout"));
        centralLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        // Meme grille et meme fond que les autres sections.
        centralLayout->setContentsMargins(24, 24, 24, 0);
        centralWidget->setAttribute(Qt::WA_StyledBackground, true);
        {
            QFile pageStyle(":/themes/anymc_pages.qss");
            if (pageStyle.open(QFile::ReadOnly | QFile::Text))
            {
                centralWidget->setStyleSheet(QString::fromUtf8(pageStyle.readAll()));
            }
        }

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

        centralLayout->addWidget(instanceToolbarRow);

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

        sidebarShell = new QWidget(MainWindow);
        sidebarShell->setObjectName(QStringLiteral("sidebarShell"));
        auto shellLayout = new QHBoxLayout(sidebarShell);
        shellLayout->setContentsMargins(0, 0, 0, 0);
        shellLayout->setSpacing(0);

        sidebarWidget = new AnyMCSidebar(sidebarShell);
        sidebarWidget->setTaskModel(MainWindow->m_taskFeedback);
        shellLayout->addWidget(sidebarWidget);

        sectionStack = m_transition = new SectionTransition(sidebarShell);
        sectionStack->setObjectName(QStringLiteral("sectionStack"));

        // L'ordre de la pile suit exactement AnyMCSidebar::Section :
        // Accueil, Instances, Decouvrir, Comptes, Parametres.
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
            QFile pageStyle(":/themes/anymc_pages.qss");
            if (pageStyle.open(QFile::ReadOnly | QFile::Text))
            {
                page->setStyleSheet(QString::fromUtf8(pageStyle.readAll()));
            }
            auto pageLayout = new QVBoxLayout(page);
            pageLayout->setContentsMargins(24, 24, 24, 24);
            pageLayout->setSpacing(16);
            pageLayout->addWidget(makeSectionHeader(page, title, subtitle));
            pageLayout->addStretch(1);
            return page;
        };

        // --- Accueil (spec 5.1) : bienvenue, carte principale, recents,
        // raccourcis, etat vide ---
        auto homePage = placeholder("homePage", QApplication::translate("MainWindow", "Accueil"),
                                    QApplication::translate("MainWindow", "Vos instances et lancements rapides."));
        // Navigation interne depuis les raccourcis : meme chemin que la
        // sidebar (sectionSelected), sans en double emettre.
        auto navigateSection = [this, MainWindow](AnyMCSidebar::Section section) {
            sidebarWidget->setCurrentSection(section);
            if (auto* window = qobject_cast<ShellWindow*>(MainWindow))
            {
                window->animateSectionChange(int(section));
            }
            if (section == AnyMCSidebar::Home)
            {
                MainWindow->refreshHome();
            }
        };
        {
            auto* box = qobject_cast<QVBoxLayout*>(homePage->layout());
            box->setSpacing(24);
            // L Accueil s ouvre sur le salut : un second titre « Accueil »
            // juste au-dessus ferait doublon avec la sidebar.
            if (auto* genericHeader = box->itemAt(0)->widget())
            {
                genericHeader->hide();
            }

            // Rangee de bienvenue : pseudo du compte actif + date (spec 5.1).
            auto* welcomeRow = new QWidget(homePage);
            welcomeRow->setObjectName(QStringLiteral("homeWelcomeRow"));
            auto* welcomeBox = new QVBoxLayout(welcomeRow);
            welcomeBox->setContentsMargins(0, 0, 0, 0);
            welcomeBox->setSpacing(2);
            homeWelcome = new QLabel(welcomeRow);
            homeWelcome->setObjectName(QStringLiteral("homeWelcome"));
            welcomeBox->addWidget(homeWelcome);
            homeDate = new QLabel(welcomeRow);
            homeDate->setObjectName(QStringLiteral("homeDate"));
            welcomeBox->addWidget(homeDate);

            playCard = new PlayCard(homePage);

            // Recents : jusqu a 3 cartes compactes, reconstruites par
            // refreshHome().
            homeRecents = new QWidget(homePage);
            homeRecents->setObjectName(QStringLiteral("homeRecents"));
            auto* recentsBox = new QVBoxLayout(homeRecents);
            recentsBox->setContentsMargins(0, 0, 0, 0);
            recentsBox->setSpacing(10);
            auto* recentsTitle =
                new QLabel(QApplication::translate("MainWindow", "R\u00e9cents"), homeRecents);
            recentsTitle->setObjectName(QStringLiteral("homeSectionLabel"));
            recentsBox->addWidget(recentsTitle);
            homeRecentsRow = new QHBoxLayout();
            homeRecentsRow->setSpacing(12);
            homeRecentsRow->setObjectName(QStringLiteral("homeRecentsRow"));
            recentsBox->addLayout(homeRecentsRow);

            // Raccourcis (spec 5.1) : Ajouter une instance, Decouvrir,
            // Parametres — cartes-actions discretes.
            homeShortcuts = new QWidget(homePage);
            homeShortcuts->setObjectName(QStringLiteral("homeShortcuts"));
            auto* shortcutsBox = new QHBoxLayout(homeShortcuts);
            shortcutsBox->setContentsMargins(0, 0, 0, 0);
            shortcutsBox->setSpacing(12);
            auto makeShortcut = [&](const QString& text, const QString& icon) {
                auto* button = new QPushButton(homeShortcuts);
                button->setObjectName(QStringLiteral("shortcutCard"));
                button->setIcon(APPLICATION->getThemedIcon(icon));
                button->setIconSize(QSize(20, 20));
                button->setCursor(Qt::PointingHandCursor);
                button->setText(text);
                // Expanding : utilise la largeur libre (sinon fige sur le
                // sizeHint, le texte est elide).
                button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                shortcutsBox->addWidget(button);
                return button;
            };
            auto* shortcutAdd =
                makeShortcut(QApplication::translate("MainWindow", "Ajouter une instance"), "new");
            auto* shortcutDiscover =
                makeShortcut(QApplication::translate("MainWindow", "D\u00e9couvrir"), "news");
            auto* shortcutSettings =
                makeShortcut(QApplication::translate("MainWindow", "Param\u00e8tres"), "settings");
            // Pas de stretch : les boutons Expanding se partagent la largeur.
            connect(shortcutAdd, &QPushButton::clicked, MainWindow, [MainWindow]() {
                QMetaObject::invokeMethod(MainWindow, "on_actionAddInstance_triggered");
            });
            connect(shortcutDiscover, &QPushButton::clicked, MainWindow,
                    [navigateSection]() { navigateSection(AnyMCSidebar::Discover); });
            connect(shortcutSettings, &QPushButton::clicked, MainWindow,
                    [navigateSection]() { navigateSection(AnyMCSidebar::Settings); });

            // Etat vide (spec 5.1) : EmptyState + Creer + lien Decouvrir.
            homeEmpty = new EmptyState(homePage);
            homeEmpty->setIcon(APPLICATION->getThemedIcon("new"));
            homeEmpty->setTitle(QApplication::translate("MainWindow", "Aucune instance"));
            homeEmpty->setSubtitle(QApplication::translate(
                "MainWindow", "Cr\u00e9ez une instance pour commencer \u00e0 jouer."));
            auto* emptyAction = homeEmpty->setAction(
                QApplication::translate("MainWindow", "Cr\u00e9er une instance"));
            connect(emptyAction, &QPushButton::clicked, MainWindow, [MainWindow]() {
                QMetaObject::invokeMethod(MainWindow, "on_actionAddInstance_triggered");
            });
            homeEmpty->hide();
            homeEmptyLink = new QPushButton(
                QApplication::translate("MainWindow", "D\u00e9couvrir des packs"), homePage);
            homeEmptyLink->setObjectName(QStringLiteral("homeEmptyLink"));
            homeEmptyLink->setFlat(true);
            homeEmptyLink->hide();
            connect(homeEmptyLink, &QPushButton::clicked, MainWindow,
                    [navigateSection]() { navigateSection(AnyMCSidebar::Discover); });

            // placeholder : header(0) + stretch ; les insertions poussent le
            // stretch en derniere position.
            box->insertWidget(1, welcomeRow);
            box->insertWidget(2, playCard);
            box->insertWidget(3, homeRecents);
            box->insertWidget(4, homeShortcuts);
            box->insertWidget(5, homeEmpty);
            box->insertWidget(6, homeEmptyLink);
        }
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
        connect(playCard, &PlayCard::folderRequested, MainWindow,
                [MainWindow]() {
                    QMetaObject::invokeMethod(MainWindow, "on_actionViewSelectedInstFolder_triggered");
                });
        MainWindow->refreshHome();
        sectionStack->addWidget(homePage);  // Accueil

        // --- Instances : la vue existante du launcher, inchangee ---
        // En-tete commun (spec 4.1/5.2) : titre + sous-titre + actions.
        {
            auto* header = makeSectionHeader(centralWidget,
                                             QApplication::translate("MainWindow", "Instances"),
                                             QApplication::translate("MainWindow", "Vos mondes, modpacks et profils."));
            auto* actions = headerActions(header);
            auto* importBtn = new QPushButton(QApplication::translate("MainWindow", "Importer un paquet"), centralWidget);
            AnyMCStyle::setButtonVariant(importBtn, AnyMCStyle::ButtonVariant::Ghost);
            connect(importBtn, &QPushButton::clicked, MainWindow, [MainWindow]() { QMetaObject::invokeMethod(MainWindow, "addInstance", QString()); });
            actions->addWidget(importBtn);
            auto* refreshBtn = new QPushButton(QApplication::translate("MainWindow", "Actualiser"), centralWidget);
            AnyMCStyle::setButtonVariant(refreshBtn, AnyMCStyle::ButtonVariant::Ghost);
            connect(refreshBtn, &QPushButton::clicked, MainWindow, [MainWindow]() { MainWindow->refreshInstances(); });
            actions->addWidget(refreshBtn);
            centralLayout->insertWidget(0, header);
        }
        sectionStack->addWidget(centralWidget);  // Instances

        // --- Decouvrir : catalogue AnyMC Packs (fonctionnalite exclusive) ---
        // Page construite avec un layout explicite : l insertion dans le
        // placeholder laissait la rangee de boutons sans taille (layout ecroule),
        // les boutons etaient donc inaccessibles.
        auto discoverPage = new QWidget(sectionStack);
        discoverPage->setObjectName(QStringLiteral("discoverPage"));
        discoverPage->setAttribute(Qt::WA_StyledBackground, true);
        {
            QFile pageStyle(":/themes/anymc_pages.qss");
            if (pageStyle.open(QFile::ReadOnly | QFile::Text))
            {
                discoverPage->setStyleSheet(QString::fromUtf8(pageStyle.readAll()));
            }
        }
        {
            auto box = new QVBoxLayout(discoverPage);
            box->setContentsMargins(24, 24, 24, 24);
            box->setSpacing(16);

            // En-tete commun (spec 4.1) : titre + sous-titre, actions a droite.
            auto* header = makeSectionHeader(discoverPage,
                                             QApplication::translate("MainWindow", "Découvrir"),
                                             QApplication::translate("MainWindow", "Packs officiels AnyMC et outils d'installation."));
            auto* headerRow = headerActions(header);

            auto addInstance = new AnimatedButton(QApplication::translate("MainWindow", "Ajouter une instance"), discoverPage);
            AnyMCStyle::setButtonVariant(addInstance, AnyMCStyle::ButtonVariant::Ghost);
            connect(addInstance, &QPushButton::clicked, MainWindow,
                    [MainWindow]() { QMetaObject::invokeMethod(MainWindow, "on_actionAddInstance_triggered"); });
            headerRow->addWidget(addInstance);

            auto importZip = new QPushButton(QApplication::translate("MainWindow", "Importer un paquet"), discoverPage);
            AnyMCStyle::setButtonVariant(importZip, AnyMCStyle::ButtonVariant::Ghost);
            connect(importZip, &QPushButton::clicked, MainWindow,
                    [MainWindow]() { QMetaObject::invokeMethod(MainWindow, "addInstance", QString()); });
            headerRow->addWidget(importZip);

            reloadPacksButton = new QPushButton(QApplication::translate("MainWindow", "Actualiser les paquets"), discoverPage);
            reloadPacksButton->setObjectName(QStringLiteral("reloadPacksButton"));
            AnyMCStyle::setButtonVariant(reloadPacksButton, AnyMCStyle::ButtonVariant::Ghost);
            headerRow->addWidget(reloadPacksButton);
            box->addWidget(header);

            m_packStatus = new QLabel(QApplication::translate("MainWindow", "Chargement du catalogue AnyMC Packs..."), discoverPage);
            m_packStatus->setObjectName(QStringLiteral("sectionSubtitle"));
            m_packStatus->setWordWrap(true);
            box->addWidget(m_packStatus);

            // Filtres (spec 5.3) : recherche par nom + version MC / loader /
            // type. Les combos sont alimentes par le catalogue dans
            // anyMCPacksReady (aucune valeur inventee).
            auto filterRow = new QHBoxLayout();
            filterRow->setSpacing(8);

            packSearch = new QLineEdit(discoverPage);
            packSearch->setObjectName(QStringLiteral("packSearch"));
            packSearch->setPlaceholderText(QApplication::translate("MainWindow", "Rechercher un pack..."));
            packSearch->setAccessibleName(QApplication::translate("MainWindow", "Search packs"));
            packSearch->setClearButtonEnabled(true);
            auto* packSearchIcon =
                new QAction(APPLICATION->getThemedIcon(QStringLiteral("magnifyingglass")), QString(), packSearch);
            packSearch->addAction(packSearchIcon, QLineEdit::LeadingPosition);
            connect(packSearch, &QLineEdit::textChanged, MainWindow, [MainWindow](const QString&) { MainWindow->applyPackFilters(); });
            filterRow->addWidget(packSearch, 1);

            packFilterVersion = new QComboBox(discoverPage);
            packFilterVersion->setAccessibleName(QApplication::translate("MainWindow", "Filter by Minecraft version"));
            packFilterVersion->setToolTip(QApplication::translate("MainWindow", "Filtrer par version Minecraft"));
            connect(packFilterVersion, &QComboBox::currentIndexChanged, MainWindow, [MainWindow](int) { MainWindow->applyPackFilters(); });
            filterRow->addWidget(packFilterVersion);

            packFilterLoader = new QComboBox(discoverPage);
            packFilterLoader->setAccessibleName(QApplication::translate("MainWindow", "Filter by loader"));
            packFilterLoader->setToolTip(QApplication::translate("MainWindow", "Filtrer par loader"));
            connect(packFilterLoader, &QComboBox::currentIndexChanged, MainWindow, [MainWindow](int) { MainWindow->applyPackFilters(); });
            filterRow->addWidget(packFilterLoader);

            packFilterType = new QComboBox(discoverPage);
            packFilterType->setAccessibleName(QApplication::translate("MainWindow", "Filter by package type"));
            packFilterType->setToolTip(QApplication::translate("MainWindow", "Filtrer par type de paquet"));
            connect(packFilterType, &QComboBox::currentIndexChanged, MainWindow, [MainWindow](int) { MainWindow->applyPackFilters(); });
            filterRow->addWidget(packFilterType);

            box->addLayout(filterRow);

            // Section « A la une » : premier paquet du catalogue filtre,
            // carte large au-dessus de la grille (spec 5.3).
            featuredBlock = new QWidget(discoverPage);
            featuredBlock->setObjectName(QStringLiteral("featuredBlock"));
            {
                auto featuredBox = new QVBoxLayout(featuredBlock);
                featuredBox->setContentsMargins(0, 0, 0, 0);
                featuredBox->setSpacing(8);
                auto featuredHeading = new QLabel(QApplication::translate("MainWindow", "À la une"), featuredBlock);
                AnyMCStyle::makeSectionHeading(featuredHeading);
                featuredBox->addWidget(featuredHeading);
                featuredLayout = new QVBoxLayout();
                featuredLayout->setContentsMargins(0, 0, 0, 0);
                featuredLayout->setSpacing(0);
                featuredBox->addLayout(featuredLayout);
            }
            featuredBlock->setVisible(false);
            box->addWidget(featuredBlock);

            // Grille defilante 3 colonnes : zone de defilement, conteneur
            // grille. Les cartes sont placees par applyPackFilters().
            packScroll = new QScrollArea(discoverPage);
            packScroll->setObjectName(QStringLiteral("packScroll"));
            packScroll->setWidgetResizable(true);
            packScroll->setFrameShape(QFrame::NoFrame);
            packScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            packContainer = new QWidget(packScroll);
            packContainer->setObjectName(QStringLiteral("packContainer"));
            // Le ressort sous la grille garde aux cartes leur hauteur
            // naturelle : une rangee seule s etirait sur toute la page.
            auto* packColumn = new QVBoxLayout(packContainer);
            packColumn->setContentsMargins(0, 0, 0, 0);
            packGrid = new QGridLayout();
            packColumn->addLayout(packGrid);
            packColumn->addStretch(1);
            packGrid->setContentsMargins(0, 0, 0, 0);
            packGrid->setSpacing(12);
            packGrid->setColumnStretch(0, 1);
            packGrid->setColumnStretch(1, 1);
            packGrid->setColumnStretch(2, 1);
            packScroll->setWidget(packContainer);
            box->addWidget(packScroll, 1);

            // Etat vide / catalogue injoignable (spec 5.3) : partage entre
            // « aucun resultat » et « erreur reseau » (action Reessayer).
            packEmpty = new EmptyState(discoverPage);
            packEmpty->setVisible(false);
            box->addWidget(packEmpty, 1);
        }
        sectionStack->addWidget(discoverPage);  // Decouvrir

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
            {
                QFile pageStyle(":/themes/anymc_pages.qss");
                if (pageStyle.open(QFile::ReadOnly | QFile::Text))
                {
                    settingsShell->setStyleSheet(QString::fromUtf8(pageStyle.readAll()));
                }
            }
            auto shellBox = new QVBoxLayout(settingsShell);
            shellBox->setContentsMargins(24, 24, 24, 24);
            shellBox->setSpacing(16);
            shellBox->addWidget(makeSectionHeader(settingsShell,
                                                  QApplication::translate("MainWindow", "Paramètres"),
                                                  QApplication::translate("MainWindow", "Réglages du lanceur et des instances.")));
            shellBox->addWidget(settingsPages, 1);
            sectionStack->addWidget(settingsShell);  // Parametres
        }
        else
        {
            sectionStack->addWidget(placeholder("settingsPage", QApplication::translate("MainWindow", "Paramètres"),
                                                QApplication::translate("MainWindow", "Réglages du lanceur et des instances.")));
        }

        shellLayout->addWidget(sectionStack, 1);

        connect(sidebarWidget, &AnyMCSidebar::sectionSelected, MainWindow, [this, MainWindow](AnyMCSidebar::Section section) {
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
            // Accueil : donnees vivantes (compte, recents, etat vide).
            if (section == AnyMCSidebar::Home)
            {
                MainWindow->refreshHome();
            }
        });
        // Section d arrivee : Accueil (spec 5.1). setCurrentSection ne fait
        // que le visuel (sans emit) — la pile sectionStack reste sur la page
        // 0 = Accueil, donc sidebar et contenu coincident.
        sidebarWidget->setCurrentSection(AnyMCSidebar::Home);

        MainWindow->setCentralWidget(sidebarShell);

        createStatusBar(MainWindow);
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
        if (MainWindow->m_statusCenter)
        {
            MainWindow->updateStatusCenter();
        }
    }  // retranslateUi
};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new MainWindow::Ui)
{
    ui->setupUi(this);

    // AnyMC : la barre du haut est supprimee. Ses actions vivent desormais dans
    // le pied de la sidebar.
    createShellFooter();

    // La barre du haut et la menu bar restent cachées : sans widget visible
    // porteur, Qt n'active jamais les raccourcis window (Ctrl+N, Ctrl+E,
    // Ctrl+I...). On attache donc toutes les actions à la fenêtre principale.
    for (auto* wrapped : std::as_const(ui->all_actions))
    {
        addAction(*wrapped);
    }

    // Catalogue AnyMC Packs : recupere au demarrage, rafraichissable a la demande.
    m_packIndex = new PackIndex(this);
    connect(m_packIndex, &PackIndex::packsReady, this, &MainWindow::anyMCPacksReady);
    connect(m_packIndex, &PackIndex::failed, this, &MainWindow::anyMCPacksFailed);
    if (ui->reloadPacksButton)
    {
        connect(ui->reloadPacksButton, &QPushButton::clicked, this, &MainWindow::reloadAnyMCPacks);
    }
    reloadAnyMCPacks();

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
    }
    // The cat background
    {
        bool cat_enable = APPLICATION->settings()->get("TheCat").toBool();
        ui->actionCAT->setChecked(cat_enable);
        // NOTE: calling the operator like that is an ugly hack to appease
        // ancient gcc...
        connect(ui->actionCAT.operator->(), &QAction::toggled, this,
                &MainWindow::onCatToggled);
        setCatBackground(cat_enable);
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

    m_statusLeft = new ElidedLabel(this);
    m_statusLeft->setFullText(tr("No instance selected"));
    m_statusCenter = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusCenter, 0);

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
    accountMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    accountMenuButton->setIcon(APPLICATION->getThemedIcon("noaccount"));

    QWidgetAction* accountMenuButtonAction = new QWidgetAction(this);
    accountMenuButtonAction->setDefaultWidget(accountMenuButton);

    // AnyMC : le bouton de comptes vit dans la barre d'etat (la barre du haut
    // est supprimee).
    if (statusBar())
    {
        accountMenuButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
        accountMenuButton->setFixedSize(34, 28);
        statusBar()->addPermanentWidget(accountMenuButton);
        // QWidgetAction::setDefaultWidget laisse le bouton masque.
        accountMenuButton->show();
    }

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
        accountMenuButton->setText(profileLabel);
    }
    else
    {
        accountMenuButton->setText(tr("Profiles"));
    }

    if (m_selectedInstance)
    {
        m_statusLeft->setFullText(m_selectedInstance->getStatusbarDescription());
    }
    else
    {
        m_statusLeft->setFullText(tr("No instance selected"));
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
            accountMenuButton->setText(profileLabel);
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
    // Accueil (spec 5.1) : le pseudo du compte actif change la bienvenue.
    refreshHome();

    MinecraftAccountPtr account = APPLICATION->accounts()->defaultAccount();

    // FIXME: this needs adjustment for MSA
    if (account && account->profileName() != "")
    {
        auto profileLabel =
            profileInUseFilter(account->profileName(), account->isInUse());
        accountMenuButton->setText(profileLabel);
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
    accountMenuButton->setText(tr("Profiles"));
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

void MainWindow::onCatToggled(bool state)
{
    setCatBackground(state);
    APPLICATION->settings()->set("TheCat", state);
}

namespace
{
template <typename T>
T non_stupid_abs(T in)
{
    if (in < 0)
    {
        return -in;
    }
    return in;
}
}  // namespace

void MainWindow::setCatBackground(bool enabled)
{
    if (enabled)
    {
        QDateTime now = QDateTime::currentDateTime();
        QDateTime birthday(QDate(now.date().year(), 11, 30), QTime(0, 0));
        QDateTime christmasStart(
            QDate(now.date().year(), 12, 5),
            QTime(0,
                  0));  // should start early December instead of on Christmas
        QDateTime christmasEnd(QDate(now.date().year(), 1, 7),
                               QTime(0, 0));  // end at midnight of the 7th
        QDateTime milkStart(QDate(now.date().year(), 6, 1),
                            QTime(0, 0));  // National Dairy Month
        QDateTime milkEnd(QDate(now.date().year(), 6, 30), QTime(0, 0));

        QString cat = "default";
        QString catStyleOpt =
            APPLICATION->settings()->get("CatStyle").toString();

        if (catStyleOpt == "Manul")
        {
            cat = "manul";
        }
        else if (catStyleOpt == "Floppa")
        {
            cat = "floppa";
        }
        else if (catStyleOpt == "Jinx")
        {
            cat = "jinx";
        }

        if (christmasStart <= now || now < christmasEnd)
        {
            cat += "Catmas";
        }
        else if (non_stupid_abs(now.daysTo(birthday)) <= 12)
        {
            cat += "Cattiversary";
        }
        else if (milkStart >= now || now < milkEnd)
        {
            cat += "Catmilk";
        }
        else
        {
            cat += "Cat";
        }

        auto cat_position = APPLICATION->settings()
                                ->get("CatPosition")
                                .toString()
                                .toLower()
                                .trimmed();
        if (cat_position != "top left" && cat_position != "bottom left" &&
            cat_position != "bottom right" && cat_position != "top right")
        {
            cat_position = "top right";
        }

        view->setStyleSheet(QString(R"(
InstanceView
{
    background-image: url(:/backgrounds/%1);
    background-attachment: fixed;
    background-clip: padding;
    background-position: %2;
    background-repeat: none;
    background-color:palette(base);
})")
                                .arg(cat, cat_position));
    }
    else
    {
        view->setStyleSheet(QString());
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

    auto desktop =
        QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    auto executable_path = APPLICATION->applicationFilePath();
    if (APPLICATION->isFlatpak())
    {
        executable_path = "flatpak run org.polymc.PolyMC ";
    }
    auto instId = m_selectedInstance->id();
    auto icon = APPLICATION->windowIcon();
    auto name = m_selectedInstance->name();
#if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    createLink(
        executable_path.toStdWString().c_str(),
        QString("%1\\Launch %2.lnk").arg(desktop, name).toStdWString().c_str(),
        QString("Launch instance %1").arg(name).toStdWString().c_str(),
        QString("-l %2").arg(instId).toStdWString().c_str());
#else
    QFile shortcut_file(QString("%1/Launch %2.desktop").arg(desktop, instId));
    if (shortcut_file.open(QFile::WriteOnly | QFile::Truncate))
    {
        QTextStream out(&shortcut_file);
        out << "[Desktop Entry]\n"
            << "Type=Application\n"
            << "Exec=" << executable_path << " -l " << instId << " %U\n"
            << "Terminal=false\n";
    }
    shortcut_file.close();
#endif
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
    updateCat();
    ui->actionCAT->setVisible(
        APPLICATION->settings()->get("ShowCatButton").toBool());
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
    APPLICATION->ShowGlobalSettings(this, "accounts");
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
    // Save the window state and geometry.
    APPLICATION->settings()->set("MainWindowState", saveState().toBase64());
    APPLICATION->settings()->set("MainWindowGeometry",
                                 saveGeometry().toBase64());
    event->accept();
    emit isClosing();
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
        m_statusLeft->setFullText(m_selectedInstance->getStatusbarDescription());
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

void MainWindow::createShellFooter()
{
    // Les actions de l'ancienne barre du haut vivent dans la barre d'etat :
    // la barre du haut est supprimee et rien n'est perdu.
    auto* bar = statusBar();
    if (!bar)
    {
        return;
    }

    bar->setContentsMargins(8, 6, 8, 6);
    bar->setSizeGripEnabled(false);

    auto addInstance = new AnimatedButton(tr("Ajouter une instance"), this);
    addInstance->setObjectName(QStringLiteral("anymcStatusPrimary"));
    addInstance->setIcon(APPLICATION->getThemedIcon("nouveau"));
    connect(addInstance, &QPushButton::clicked, this, &MainWindow::on_actionAddInstance_triggered);
    bar->addWidget(addInstance);

    if (ui->foldersMenuButton)
    {
        ui->foldersMenuButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
        ui->foldersMenuButton->setFixedSize(34, 28);
        bar->addWidget(ui->foldersMenuButton);
        // QWidgetAction::setDefaultWidget laisse le bouton masque : sans
        // show() explicite, la barre d'etat ne l'affiche jamais.
        ui->foldersMenuButton->show();
    }
    if (ui->helpMenuButton)
    {
        ui->helpMenuButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
        ui->helpMenuButton->setFixedSize(34, 28);
        bar->addWidget(ui->helpMenuButton);
        ui->helpMenuButton->show();
    }
    // Le bouton de comptes est cree plus tard dans setupUi et stylé la-bas
    // (QWidgetAction::setDefaultWidget le masque, show() requis).

    // Indicateur de taches actives (spec 4.1) : pastille + compteur, clic
    // -> popover des taches. Meme modele que l indicateur de la sidebar.
    if (m_taskFeedback)
    {
        auto* tasks = new TaskIndicator(m_taskFeedback, this);
        bar->addPermanentWidget(tasks);
    }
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

// Accueil (spec 5.1) : bienvenue, visibilite des blocs, recents.
void MainWindow::refreshHome()
{
    if (!ui->homeWelcome || !ui->playCard)
    {
        return;
    }
    if (m_selectedInstance)
    {
        // Dernier lancement / badges de la carte principale.
        ui->playCard->setInstance(m_selectedInstance.get());
    }

    // Bienvenue : pseudo du compte actif + date du jour (secondaire).
    auto account = APPLICATION->accounts()->defaultAccount();
    if (account && !account->profileName().isEmpty())
    {
        ui->homeWelcome->setText(tr("Bonjour, %1").arg(account->profileName()));
    }
    else
    {
        ui->homeWelcome->setText(tr("Bonjour"));
    }
    // Marge de securite : le sizeHint sous-estime le rendu reel (police QSS
    // appliquee apres) -> le pseudo etait coupe ("SteveTes"). Differe : au
    // moment du rafraichissement, le style QSS n est pas encore applique et
    // la metrique serait calculee sur la police par defaut.
    QTimer::singleShot(0, this, [this]() {
        ui->homeWelcome->setMinimumWidth(
            QFontMetrics(ui->homeWelcome->font()).horizontalAdvance(ui->homeWelcome->text()) + 12);
    });
    ui->homeDate->setText(
        QLocale::system().toString(QDate::currentDate(), QLocale::LongFormat));
    // Meme marge que homeWelcome : metrique reelle, sinon la date est coupe.
    QTimer::singleShot(0, this, [this]() {
        ui->homeDate->setMinimumWidth(
            QFontMetrics(ui->homeDate->font()).horizontalAdvance(ui->homeDate->text()) + 12);
    });

    auto instances = APPLICATION->instances();
    const bool hasInstances = instances && instances->count() > 0;
    ui->playCard->setVisible(hasInstances);
    ui->homeShortcuts->setVisible(hasInstances);
    ui->homeEmpty->setVisible(!hasInstances);
    ui->homeEmptyLink->setVisible(!hasInstances);
    ui->homeRecents->setVisible(false);
    if (!hasInstances)
    {
        return;
    }

    // Recents : jusqu a 3 instances deja lancees, plus recentes d abord.
    QList<InstancePtr> recent;
    for (int i = 0; i < instances->count(); ++i)
    {
        auto inst = instances->at(i);
        if (inst && inst->lastLaunch() > 0)
        {
            recent << inst;
        }
    }
    std::sort(recent.begin(), recent.end(),
              [](const InstancePtr& a, const InstancePtr& b) {
                  return a->lastLaunch() > b->lastLaunch();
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
    if (recent.isEmpty())
    {
        return;
    }
    ui->homeRecents->setVisible(true);

    for (const auto& inst : recent)
    {
        auto* button = new QPushButton(ui->homeRecents);
        button->setObjectName(QStringLiteral("recentCard"));
        // Expanding : la carte occupe la place libre de la rangee au lieu de
        // rester ecrasee sur son sizeHint (le wordWrap l etait reduit a la
        // largeur d un mot, le texte etait coupe).
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        // QPushButton n'interprete pas le HTML : contenu via QLabel riche.
        auto* row = new QHBoxLayout(button);
        row->setContentsMargins(14, 12, 14, 12);
        row->setSpacing(12);
        // Hauteur : min-height de #recentCard (le sizeHint d un QPushButton
        // ignore son layout interne).
        button->setCursor(Qt::PointingHandCursor);
        auto* iconLabel = new QLabel(button);
        iconLabel->setPixmap(
            APPLICATION->icons()->getIcon(inst->iconKey()).pixmap(36, 36));
        iconLabel->setFixedSize(36, 36);
        auto* textColumn = new QVBoxLayout();
        textColumn->setSpacing(2);
        auto* nameLabel = new ElidedLabel(button);
        nameLabel->setObjectName(QStringLiteral("recentName"));
        nameLabel->setFullText(inst->name());
        auto* metaLabel = new ElidedLabel(button);
        metaLabel->setObjectName(QStringLiteral("recentMeta"));
        metaLabel->setFullText(
            QStringList{ InstanceMeta::versionLabel(inst.get()),
                         InstanceMeta::loaderDisplayName(InstanceMeta::loaderLabel(inst.get())),
                         InstanceMeta::lastLaunchStamp(inst.get()) }
                .join(QStringLiteral("  \u00b7  ")));
        textColumn->addWidget(nameLabel);
        textColumn->addWidget(metaLabel);
        button->setAccessibleName(inst->name());
        row->addWidget(iconLabel);
        row->addLayout(textColumn, 1);
        button->setToolTip(tr("Clic : s\u00e9lectionner \u2022 double clic : lancer"));
        // Clic = selection, double clic = lancement (spec 5.1).
        auto timer = std::make_shared<QElapsedTimer>();
        const QString id = inst->id();
        connect(button, &QPushButton::clicked, this, [this, timer, id]() {
            const bool doubleClick = timer->isValid() && timer->elapsed() < 400;
            setSelectedInstanceById(id);
            if (doubleClick)
            {
                launchSelectedInstance();
            }
            timer->restart();
        });
        ui->homeRecentsRow->addWidget(button);
    }
    // Pas de stretch : les cartes Expanding se partagent toute la largeur.
}

void MainWindow::reloadAnyMCPacks()
{
    if (ui->m_packStatus)
    {
        ui->m_packStatus->setText(tr("Chargement du catalogue AnyMC Packs..."));
    }
    if (m_packIndex)
    {
        m_packIndex->reload();
    }
}

void MainWindow::anyMCPacksReady(const QVector<AnyMCPack>& packs)
{
    if (ui->m_packStatus)
    {
        ui->m_packStatus->clear();
    }
    if (!ui->packContainer || !ui->packGrid || !ui->featuredLayout)
    {
        return;
    }

    // Une installation est suivie par sa carte : la detruire ici laissait la
    // tache ecrire dans un widget libere (plantage). On garde les cartes et
    // on recharge le catalogue des que l installation est finie.
    for (auto* card : std::as_const(ui->m_packCards))
    {
        if (card->isBusy())
        {
            m_packReloadPending = true;
            applyPackFilters();
            if (ui->m_packStatus)
            {
                ui->m_packStatus->setText(
                    tr("Installation en cours : le catalogue sera actualisé ensuite."));
            }
            return;
        }
    }

    // Vider les deux emplacements (grille + A la une) : les cartes sont
    // recrrees a chaque chargement de catalogue.
    while (auto item = ui->packGrid->takeAt(0))
    {
        delete item->widget();
        delete item;
    }
    while (auto item = ui->featuredLayout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }
    ui->m_packCards.clear();
    m_anyMCPacks = packs;

    for (const auto& pack : packs)
    {
        auto card = new PackCard(pack, ui->packContainer);
        connect(card, &PackCard::installRequested, this, [this, card](const AnyMCPack& pack) {
            // Etats transitoires (en cours / echec) pilotes par la carte :
            // l etat persiste (PackInstallState) n est mis a jour qu apres succes.
            card->setBusy(true);
            auto task = new AnyMCPackInstallTask(pack, this);
            connect(task, &Task::progress, card, &PackCard::setProgress);
            const QPointer<PackCard> guard(card);
            auto reloadIfPending = [this]() {
                if (m_packReloadPending)
                {
                    m_packReloadPending = false;
                    reloadAnyMCPacks();
                }
            };
            connect(task, &Task::failed, this, [guard, reloadIfPending](const QString& reason) {
                // Le toast d echec est emis par TaskFeedbackModel (finished).
                if (guard)
                {
                    guard->setInstallFailed(reason);
                }
                reloadIfPending();
            });
            connect(task, &Task::succeeded, this, [this, guard, reloadIfPending]() {
                if (guard)
                {
                    guard->setBusy(false);
                }
                refreshPackStates();
                refreshInstances();
                reloadIfPending();
                // Le toast de succes est emis par TaskFeedbackModel (finished).
            });
            startTask(task, tr("Installation de %1").arg(pack.name));
        });
        ui->m_packCards.append(card);
    }

    // Filtres alimentes par le catalogue : valeurs distinctes triees,
    // aucune valeur inventee (spec 5.3).
    auto fillFilter = [](QComboBox* box, QStringList values, const QString& allLabel) {
        if (!box)
        {
            return;
        }
        const QString previous = box->currentData().toString();
        values.sort();
        values.removeDuplicates();
        box->clear();
        box->addItem(allLabel, QString());
        for (const auto& value : values)
        {
            box->addItem(value, value);
        }
        const int restore = box->findData(previous);
        box->setCurrentIndex(restore >= 0 ? restore : 0);
    };
    QStringList versions;
    QStringList loaders;
    QStringList types;
    for (const auto& pack : packs)
    {
        versions << pack.minecraftVersion;
        loaders << pack.loader;
        types << pack.packageType;
    }
    fillFilter(ui->packFilterVersion, versions, tr("Toutes les versions"));
    fillFilter(ui->packFilterLoader, loaders, tr("Tous les loaders"));
    fillFilter(ui->packFilterType, types, tr("Tous les types"));

    applyPackFilters();
    // Afficher l etat persiste (Installé / Mettre à jour) des la creation
    // des cartes, pas seulement apres un succes d installation.
    refreshPackStates();
}

void MainWindow::applyPackFilters()
{
    if (!ui->packGrid || !ui->featuredLayout || !ui->packScroll || !ui->packEmpty || !ui->featuredBlock)
    {
        return;
    }

    // Retirer les cartes des layouts sans les detruire : elles sont
    // repositionnees ci-dessous (grille ou A la une).
    while (auto item = ui->packGrid->takeAt(0))
    {
        delete item;
    }
    while (auto item = ui->featuredLayout->takeAt(0))
    {
        delete item;
    }

    const QString needle = ui->packSearch ? ui->packSearch->text().trimmed() : QString();
    const QString version = ui->packFilterVersion ? ui->packFilterVersion->currentData().toString() : QString();
    const QString loader = ui->packFilterLoader ? ui->packFilterLoader->currentData().toString() : QString();
    const QString type = ui->packFilterType ? ui->packFilterType->currentData().toString() : QString();

    QVector<PackCard*> visible;
    for (auto card : ui->m_packCards)
    {
        // Retiree du layout, une carte reste affichee a son ancienne place :
        // on cache tout, seules les cartes retenues sont remontrees.
        card->hide();
        const auto& pack = card->pack();
        if (!needle.isEmpty() && !pack.name.contains(needle, Qt::CaseInsensitive))
        {
            continue;
        }
        if (!version.isEmpty() && pack.minecraftVersion != version)
        {
            continue;
        }
        if (!loader.isEmpty() && pack.loader != loader)
        {
            continue;
        }
        if (!type.isEmpty() && pack.packageType != type)
        {
            continue;
        }
        visible.append(card);
    }

    if (visible.isEmpty())
    {
        ui->featuredBlock->setVisible(false);
        ui->packScroll->setVisible(false);
        ui->packEmpty->setVisible(true);
        ui->packEmpty->clearAction();
        ui->packEmpty->clearSecondaryAction();
        if (m_anyMCPacks.isEmpty())
        {
            ui->packEmpty->setIcon(APPLICATION->getThemedIcon(QStringLiteral("paquet")));
            ui->packEmpty->setTitle(tr("Aucun pack disponible"));
            ui->packEmpty->setSubtitle(tr("Le catalogue AnyMC Packs est vide."));
        }
        else
        {
            ui->packEmpty->setIcon(APPLICATION->getThemedIcon(QStringLiteral("magnifyingglass")));
            ui->packEmpty->setTitle(tr("Aucun pack ne correspond"));
            ui->packEmpty->setSubtitle(tr("Modifiez la recherche ou les filtres."));
        }
        return;
    }

    ui->packEmpty->setVisible(false);
    ui->featuredBlock->setVisible(true);
    ui->packScroll->setVisible(true);

    // 1re carte visible : « A la une » (large). Le reste : grille 3 colonnes.
    auto* featured = visible.first();
    ui->featuredLayout->addWidget(featured);
    featured->show();
    for (int i = 1; i < visible.size(); ++i)
    {
        auto* card = visible[i];
        ui->packGrid->addWidget(card, (i - 1) / 3, (i - 1) % 3);
        card->show();
    }

    // La page Decouvrir peut etre cachee : activer les layouts pour que les
    // cartes soient peintes des leur premier affichage.
    ui->packGrid->activate();
    ui->featuredLayout->activate();
    if (ui->packScroll->parentWidget() && ui->packScroll->parentWidget()->layout())
    {
        ui->packScroll->parentWidget()->layout()->activate();
    }
}

void MainWindow::refreshPackStates()
{
    if (ui->m_packCards.isEmpty())
    {
        return;
    }
    AnyMC::PackInstallState state(APPLICATION->settings());
    for (int i = 0; i < ui->m_packCards.size() && i < m_anyMCPacks.size(); ++i)
    {
        const auto& pack = m_anyMCPacks[i];
        auto card = ui->m_packCards[i];
        // Etats transitoires (installation en cours / echec + retry) : la
        // carte les pilote, ne pas les ecraser depuis l etat persiste.
        if (card->isBusy() || card->hasFailed())
        {
            continue;
        }
        const auto status = state.statusFor(pack.id, pack.version);
        switch (status)
        {
            case AnyMC::PackInstallState::Status::Installed:
                card->setInstallStatus(PackCard::InstallStatus::Installed, pack.version);
                break;
            case AnyMC::PackInstallState::Status::UpdateAvailable:
                card->setInstallStatus(PackCard::InstallStatus::UpdateAvailable, state.installedVersion(pack.id));
                break;
            case AnyMC::PackInstallState::Status::NotInstalled:
            default:
                card->setInstallStatus(PackCard::InstallStatus::NotInstalled, QString());
                break;
        }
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

void MainWindow::anyMCPacksFailed(const QString& reason)
{
    if (!ui->packEmpty)
    {
        if (ui->m_packStatus)
        {
            ui->m_packStatus->setText(reason);
        }
        return;
    }
    // Spec 5.3 : catalogue injoignable -> etat vide + action Reessayer.
    if (ui->m_packStatus)
    {
        ui->m_packStatus->clear();
    }
    ui->featuredBlock->setVisible(false);
    ui->packScroll->setVisible(false);
    ui->packEmpty->setVisible(true);
    ui->packEmpty->clearAction();
    ui->packEmpty->clearSecondaryAction();
    ui->packEmpty->setIcon(APPLICATION->getThemedIcon(QStringLiteral("connexion")));
    ui->packEmpty->setTitle(tr("Catalogue indisponible"));
    ui->packEmpty->setSubtitle(reason);
    auto* retry = ui->packEmpty->setAction(tr("Réessayer"));
    connect(retry, &QPushButton::clicked, this, &MainWindow::reloadAnyMCPacks);
}

void MainWindow::selectionBad()
{
    // start by reseting everything...
    m_selectedInstance = nullptr;
    if (ui->playCard)
    {
        ui->playCard->setInstance(nullptr);
    }

    statusBar()->clearMessage();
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
    m_statusCenter->setVisible(
        APPLICATION->settings()->get("ShowGlobalGameTime").toBool());

    int timePlayed = APPLICATION->instances()->getTotalPlayTime();
    if (timePlayed > 0)
    {
        m_statusCenter->setText(
            tr("Total playtime: %1").arg(Time::prettifyDuration(timePlayed)));
    }
}

void MainWindow::updateCat()
{
    setCatBackground(APPLICATION->settings()->get("TheCat").toBool());
}

void MainWindow::refreshCurrentInstance(bool /*running*/)
{
    auto current = view->selectionModel()->currentIndex();
    instanceChanged(current, current);
    // Accueil : dernier lancement / recents apres un lancement (spec 5.1).
    refreshHome();
}

#include "moc_MainWindow.cpp"
