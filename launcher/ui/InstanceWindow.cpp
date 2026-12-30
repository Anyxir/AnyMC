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

#include "InstanceWindow.h"
#include "Application.h"
#include "DesktopServices.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>
#include <QPushButton>
#include <QCloseEvent>
#include <QByteArray>
#include <QString>
#include <memory>

#ifdef Q_OS_WIN
#include "ui/widgets/TitleBar.h"
#endif
#include "ui/instanceview/InstanceMeta.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/ElidedLabel.h"
#include "ui/widgets/GlassTabs.h"
#include "ui/widgets/PageContainer.h"

#include "InstancePageProvider.h"
#include "minecraft/MinecraftInstance.h"
#include "settings/SettingsObject.h"

#include "icons/IconList.h"

namespace
{
struct Group
{
    const char* label;
    QStringList pages;
};

// Les identifiants sont ceux des pages (BasePage::id).
const QList<Group>& groups()
{
    static const QList<Group> list{
        { QT_TRANSLATE_NOOP("InstanceWindow", "Contenu"),
          { "mods", "coremods", "resourcepacks", "texturepacks", "shaderpacks",
            "datapacks" } },
        { QT_TRANSLATE_NOOP("InstanceWindow", "Mondes et serveurs"),
          { "worlds", "servers" } },
        { QT_TRANSLATE_NOOP("InstanceWindow", "Captures"), { "screenshots" } },
        { QT_TRANSLATE_NOOP("InstanceWindow", "Journaux"),
          { "console", "logs" } },
        { QT_TRANSLATE_NOOP("InstanceWindow", "Réglages"), {} },
    };
    return list;
}

// Une page inconnue tombe dans Reglages : aucune ne peut devenir introuvable.
int groupOf(const QString& page)
{
    for (int i = 0; i < groups().size() - 1; ++i)
    {
        if (groups().at(i).pages.contains(page))
        {
            return i;
        }
    }
    return int(groups().size()) - 1;
}
}  // namespace

InstanceWindow::InstanceWindow(InstancePtr instance, QWidget* parent)
    : QMainWindow(parent), m_instance(instance)
{
    if (parent)
    {
        // QMainWindow se declare toujours fenetre, meme avec un parent.
        setWindowFlags(Qt::Widget);
    }
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName(QStringLiteral("instancePage"));

    auto icon = APPLICATION->icons()->getIcon(m_instance->iconKey());
    QString windowTitle = tr("Console window for ") + m_instance->name();

    // Set window properties
    {
        setWindowIcon(icon);
        setWindowTitle(windowTitle);
    }

    {
        // Integree, la page laisse voir le decor de la fenetre principale.
        auto* page = parent ? new QWidget(this) : new GlassBackdrop(this);
        auto* outer = new QVBoxLayout(page);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);
#ifdef Q_OS_WIN
        if (!parent)
        {
            outer->addSpacing(4);
            outer->addWidget(new TitleBar(this, page));
        }
#endif
        auto* box = new QVBoxLayout;
        outer->addLayout(box, 1);
        // Le verre des onglets porte sa marge d'ombre : le reste s'aligne
        // dessus.
        constexpr int kInset = GlassPanel::kShadow;
        box->setContentsMargins((parent ? 16 : 28) - kInset, 8, 28, 24);
        box->setSpacing(4);
        box->addWidget(createHeader());

        QStringList labels;
        for (const auto& group : groups())
        {
            labels.append(tr(group.label));
        }
        m_tabs = new GlassTabs(labels, page);
        box->addWidget(m_tabs);

        auto* contentRow = new QHBoxLayout;
        contentRow->setContentsMargins(kInset, 0, 0, 0);
        auto* surface = new QFrame(page);
        surface->setObjectName(QStringLiteral("contentSurface"));
        auto* surfaceBox = new QVBoxLayout(surface);
        surfaceBox->setContentsMargins(14, 14, 14, 14);
        surfaceBox->setSpacing(10);
        m_subTabs = new QWidget(surface);
        m_subTabsRow = new QHBoxLayout(m_subTabs);
        m_subTabsRow->setContentsMargins(0, 0, 0, 0);
        m_subTabsRow->setSpacing(6);
        surfaceBox->addWidget(m_subTabs);

        auto provider = std::make_shared<InstancePageProvider>(m_instance);
        m_container = new PageContainer(
            provider.get(), m_instance->isRunning() ? "console" : "mods",
            surface);
        m_container->setParentContainer(this);
        m_container->hideNavigation();
        surfaceBox->addWidget(m_container, 1);
        contentRow->addWidget(surface);
        box->addLayout(contentRow, 1);
        setCentralWidget(page);

        connect(m_tabs, &GlassTabs::activated, this, [this](int group) {
            for (auto* candidate : m_container->pages())
            {
                if (groupOf(candidate->id()) == group &&
                    candidate->shouldDisplay())
                {
                    selectPage(candidate->id());
                    return;
                }
            }
            // Rien a montrer dans ce groupe : l'onglet ne change pas.
            updateNavigation();
        });
        connect(m_container, &PageContainer::selectedPageChanged, this,
                [this](BasePage*, BasePage* selected) {
                    m_page = selected->id();
                    updateNavigation();
                });
        connect(m_container, &PageContainer::refreshed, this,
                &InstanceWindow::updateNavigation);
        for (auto* candidate : m_container->pages())
        {
            if (candidate->shouldDisplay() &&
                (m_page.isEmpty() ||
                 candidate->id() ==
                     (m_instance->isRunning() ? "console" : "mods")))
            {
                m_page = candidate->id();
            }
        }
        updateNavigation();
        updateLaunchButtons();
        updateHeader();
    }

    if (isWindow())
    {
        restoreState(QByteArray::fromBase64(
            APPLICATION->settings()->get("ConsoleWindowState").toByteArray()));
        restoreGeometry(QByteArray::fromBase64(
            APPLICATION->settings()
                ->get("ConsoleWindowGeometry")
                .toByteArray()));
    }

    // set up instance and launch process recognition
    {
        auto launchTask = m_instance->getLaunchTask();
        instanceLaunchTaskChanged(launchTask);
        connect(m_instance.get(), &BaseInstance::launchTaskChanged, this,
                &InstanceWindow::instanceLaunchTaskChanged);
        connect(m_instance.get(), &BaseInstance::runningStatusChanged, this,
                &InstanceWindow::runningStateChanged);
        connect(m_instance.get(), &BaseInstance::suspendStatusChanged, this,
                &InstanceWindow::updateLaunchButtons);
    }

    // set up instance destruction detection
    {
        connect(m_instance.get(), &BaseInstance::statusChanged, this,
                &InstanceWindow::on_instanceStatusChanged);
        connect(m_instance.get(), &BaseInstance::propertiesChanged, this,
                &InstanceWindow::updateHeader);
    }
    if (isWindow())
    {
        show();
    }
}

QWidget* InstanceWindow::createHeader()
{
    auto* header = new QWidget(this);
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(GlassPanel::kShadow, 0, 0, 0);
    row->setSpacing(12);

    const auto toolButton = [header](const QString& icon, const QString& tip) {
        auto* button = new QToolButton(header);
        button->setObjectName(QStringLiteral("pageMore"));
        button->setIcon(APPLICATION->getThemedIcon(icon));
        button->setIconSize(QSize(18, 18));
        button->setToolTip(tip);
        button->setAccessibleName(tip);
        button->setFocusPolicy(Qt::TabFocus);
        return button;
    };

    if (!isWindow())
    {
        auto* back = toolButton("chevron-left", tr("Retour à Jouer"));
        connect(back, &QToolButton::clicked, this,
                &InstanceWindow::backRequested);
        row->addWidget(back);
    }
    m_icon = new QLabel(header);
    m_icon->setFixedSize(56, 56);
    m_icon->setAlignment(Qt::AlignCenter);
    row->addWidget(m_icon);

    auto* column = new QVBoxLayout;
    column->setSpacing(0);
    column->addStretch(1);
    m_name = new ElidedLabel(header);
    m_name->setObjectName(QStringLiteral("sectionTitle"));
    column->addWidget(m_name);
    m_meta = new ElidedLabel(header);
    m_meta->setObjectName(QStringLiteral("sectionSubtitle"));
    column->addWidget(m_meta);
    column->addStretch(1);
    row->addLayout(column, 1);

    auto* folder = toolButton("folder", tr("Ouvrir le dossier"));
    connect(folder, &QToolButton::clicked, this, [this]() {
        DesktopServices::openPath(m_instance->instanceRoot());
    });
    row->addWidget(folder);

    auto* more = toolButton("ellipsis", tr("Plus d'actions"));
    more->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(more);
    m_launchOfflineAction =
        menu->addAction(tr("Launch Offline"), this,
                        &InstanceWindow::on_btnLaunchMinecraftOffline_clicked);
    m_launchDemoAction =
        menu->addAction(tr("Launch Demo"), this,
                        &InstanceWindow::on_btnLaunchMinecraftDemo_clicked);
    m_pauseAction =
        menu->addAction(tr("Pause"), this,
                        &InstanceWindow::on_btnPauseMinecraft_clicked);
    more->setMenu(menu);
    row->addWidget(more);

    m_killButton = new QPushButton(header);
    AnyMCStyle::setButtonSize(m_killButton, AnyMCStyle::ButtonSize::Large);
    connect(m_killButton, &QPushButton::clicked, this,
            &InstanceWindow::on_btnKillMinecraft_clicked);
    row->addWidget(m_killButton);
    return header;
}

void InstanceWindow::updateHeader()
{
    m_icon->setPixmap(APPLICATION->icons()
                          ->getIcon(m_instance->iconKey())
                          .pixmap(QSize(56, 56), devicePixelRatioF()));
    m_name->setFullText(m_instance->name());
    QStringList meta{
        InstanceMeta::versionLabel(m_instance.get()),
        InstanceMeta::loaderDisplayName(
            InstanceMeta::loaderLabel(m_instance.get())),
        m_instance->isRunning() ? tr("Partie en cours")
                                : InstanceMeta::lastLaunchStamp(
                                      m_instance.get()),
    };
    meta.removeAll(QString());
    m_meta->setFullText(meta.join(QStringLiteral("  ·  ")));
}

void InstanceWindow::updateNavigation()
{
    const int group = groupOf(m_page);
    m_tabs->setCurrentIndex(group);

    while (auto* item = m_subTabsRow->takeAt(0))
    {
        if (auto* widget = item->widget())
        {
            // Le bouton clique peut etre celui qui nous appelle.
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
    int count = 0;
    for (auto* page : m_container->pages())
    {
        if (groupOf(page->id()) != group || !page->shouldDisplay())
        {
            continue;
        }
        auto* chip = new QPushButton(page->displayName(), m_subTabs);
        chip->setObjectName(QStringLiteral("subTab"));
        chip->setCheckable(true);
        chip->setChecked(page->id() == m_page);
        chip->setCursor(Qt::PointingHandCursor);
        connect(chip, &QPushButton::clicked, this,
                [this, chip, id = page->id()]() {
                    chip->setChecked(id == m_page);
                    selectPage(id);
                });
        m_subTabsRow->addWidget(chip);
        ++count;
    }
    m_subTabsRow->addStretch(1);
    m_subTabs->setVisible(count > 1);
}

void InstanceWindow::on_instanceStatusChanged(BaseInstance::Status,
                                              BaseInstance::Status newStatus)
{
    if (newStatus == BaseInstance::Status::Gone)
    {
        m_doNotSave = true;
        close();
    }
}

void InstanceWindow::updateLaunchButtons()
{
    const bool running = m_instance->isRunning();
    const bool canLaunch = !running && m_instance->canLaunch();
    m_launchOfflineAction->setEnabled(canLaunch);
    auto* minecraft = dynamic_cast<MinecraftInstance*>(m_instance.get());
    // Disable demo-mode if not available.
    m_launchDemoAction->setEnabled(canLaunch && minecraft &&
                                   minecraft->supportsDemo());

    m_killButton->setEnabled(running || canLaunch);
    m_killButton->setText(running ? tr("Arrêter") : tr("Jouer"));
    m_killButton->setToolTip(running ? tr("Kill the running instance")
                                     : tr("Launch the instance"));
    m_killButton->setIcon(
        running ? QIcon()
                : QIcon(QStringLiteral(
                      ":/icons/anymc/scalable/ui-play-on-accent.svg")));
    AnyMCStyle::setButtonVariant(m_killButton,
                                 running ? AnyMCStyle::ButtonVariant::Danger
                                         : AnyMCStyle::ButtonVariant::Primary);

    m_pauseAction->setVisible(m_instance->canSuspend());
    m_pauseAction->setText(m_instance->isSuspended() ? tr("Resume")
                                                     : tr("Pause"));
}

void InstanceWindow::on_btnLaunchMinecraftOffline_clicked()
{
    APPLICATION->launch(m_instance, false, false, nullptr);
}

void InstanceWindow::on_btnLaunchMinecraftDemo_clicked()
{
    APPLICATION->launch(m_instance, false, true, nullptr);
}

void InstanceWindow::instanceLaunchTaskChanged(
    shared_qobject_ptr<LaunchTask> proc)
{
    m_proc = proc;
}

void InstanceWindow::runningStateChanged(bool running)
{
    updateLaunchButtons();
    updateHeader();
    m_container->refreshContainer();
    if (running)
    {
        selectPage("console");
    }
}

void InstanceWindow::closeEvent(QCloseEvent* event)
{
    bool proceed = true;
    if (!m_doNotSave)
    {
        proceed &= m_container->prepareToClose();
    }

    if (!proceed)
    {
        // Close events are accepted by default, so this has to be explicit to
        // keep the window open
        event->ignore();
        return;
    }

    if (isWindow())
    {
        APPLICATION->settings()->set("ConsoleWindowState",
                                     saveState().toBase64());
        APPLICATION->settings()->set("ConsoleWindowGeometry",
                                     saveGeometry().toBase64());
    }
    emit isClosing();
    event->accept();
}

bool InstanceWindow::saveAll()
{
    return m_container->saveAll();
}

void InstanceWindow::on_btnPauseMinecraft_clicked()
{
    auto launchTask = m_instance->getLaunchTask();
    if (!launchTask || !m_instance->canSuspend())
    {
        return;
    }
    if (m_instance->isSuspended())
    {
        launchTask->resume();
    }
    else
    {
        launchTask->suspend();
    }
}

void InstanceWindow::on_btnKillMinecraft_clicked()
{
    if (m_instance->isRunning())
    {
        APPLICATION->kill(m_instance);
    }
    else
    {
        APPLICATION->launch(m_instance, true, false, nullptr);
    }
}

QString InstanceWindow::instanceId()
{
    return m_instance->id();
}

bool InstanceWindow::selectPage(QString pageId)
{
    return m_container->selectPage(pageId);
}

void InstanceWindow::refreshContainer()
{
    m_container->refreshContainer();
}

InstanceWindow::~InstanceWindow()
{
}

bool InstanceWindow::requestClose()
{
    if (m_container->prepareToClose())
    {
        close();
        return true;
    }
    return false;
}

#include "moc_InstanceWindow.cpp"
