#include "Application.h"
#include "ExternalResourcesPage.h"
#include "ui_ExternalResourcesPage.h"

#include "DesktopServices.h"
#include "InstanceList.h"
#include "minecraft/mod/Mod.h"
#include "minecraft/mod/Resource.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "minecraft/mod/ResourcePack.h"
#include "ui/Motion.h"
#include "ui/GuiUtil.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/pages/modplatform/LogoCache.h"
#include "ui/widgets/ContentList.h"
#include "ui/widgets/EmptyState.h"
#include "ui/widgets/ModListView.h"

#include <QAction>
#include <QEvent>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QWidget>

#include <utility>

namespace
{
QRect switchRect(const QRect& row)
{
    return QRect(row.right() - 14 - 38, row.center().y() - 11, 38, 22);
}

QRect trashRect(const QRect& row)
{
    return QRect(switchRect(row).left() - 14 - 32, row.center().y() - 16, 32,
                 32);
}
}  // namespace

/*! Une ligne par contenu : icone, nom, version, auteur, description,
 *  corbeille et bascule. */
class ContentDelegate : public QStyledItemDelegate
{
public:
    explicit ContentDelegate(ExternalResourcesPage* page)
        : QStyledItemDelegate(page), m_page(page)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem&,
                   const QModelIndex&) const override
    {
        return QSize(200, ContentRow::kHeight);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        auto& resource = m_page->m_model->at(
            m_page->m_filterModel->mapToSource(index).row());
        const auto project = m_page->m_projects.value(
            resource.fileinfo().absoluteFilePath());

        static const QRegularExpression colorCodes(QStringLiteral("§."));
        ContentRow row;
        row.title = resource.name().remove(colorCodes);
        row.dimmed = !resource.enabled();
        row.description = project.description;
        QStringList meta;
        if (auto* mod = dynamic_cast<Mod*>(&resource))
        {
            meta << mod->version() << mod->authors().value(0);
            if (mod->metadata() && mod->metadata()->do_updates == "false")
            {
                meta << ExternalResourcesPage::tr("version bloquée");
            }
            if (!mod->description().isEmpty())
            {
                row.description = mod->description();
            }
            row.icon = QPixmap::fromImage(mod->details().icon);
        }
        else if (auto* pack = dynamic_cast<ResourcePack*>(&resource))
        {
            meta << project.title;
            const QString own = pack->description().remove(colorCodes);
            if (!own.isEmpty())
            {
                row.description = own;
            }
            row.icon = pack->image(QSize(96, 96));
        }
        else
        {
            meta << project.title;
        }
        meta.removeAll(QString());
        meta.removeAll(row.title);
        row.meta = meta.join(QStringLiteral("  ·  "));
        if (row.icon.isNull() && !project.iconUrl.isEmpty())
        {
            row.icon = m_page->m_logos->icon(project.id, project.iconUrl)
                           .pixmap(QSize(96, 96));
        }
        const QRect trash = trashRect(option.rect);
        painter->save();
        auto* motion = ListMotion::of(option);
        if (motion)
        {
            motion->enter(painter, option.rect);
        }
        row.paint(painter, option, trash.left());

        const bool active = m_page->m_controlsEnabled;
        const auto* view =
            qobject_cast<const QAbstractItemView*>(option.widget);
        const QPoint mouse =
            view ? view->viewport()->mapFromGlobal(QCursor::pos()) : QPoint();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setOpacity(painter->opacity() * (active ? 1.0 : 0.4));
        painter->setPen(Qt::NoPen);
        if (active && (option.state & QStyle::State_MouseOver) &&
            trash.contains(mouse))
        {
            painter->setBrush(QColor(224, 108, 96, 50));
            painter->drawRoundedRect(trash, 16, 16);
        }
        APPLICATION->getThemedIcon("trash").paint(
            painter, trash.adjusted(8, 8, -8, -8));

        const QRectF track = switchRect(option.rect);
        const qreal on = motion ? motion->toggle(index, resource.enabled())
                                : (resource.enabled() ? 1.0 : 0.0);
        const auto mix = [on](const QColor& off, const QColor& lit) {
            return QColor::fromRgbF(
                off.redF() + (lit.redF() - off.redF()) * on,
                off.greenF() + (lit.greenF() - off.greenF()) * on,
                off.blueF() + (lit.blueF() - off.blueF()) * on);
        };
        painter->setBrush(
            mix(QColor(0x4a, 0x41, 0x37), QColor(0xdc, 0xb7, 0x5f)));
        painter->drawRoundedRect(track, 11, 11);
        painter->setBrush(
            mix(QColor(0xc9, 0xc0, 0xb0), QColor(0x1c, 0x15, 0x07)));
        painter->drawEllipse(
            QRectF(track.left() + 3 + (track.width() - 22) * on,
                   track.top() + 3, 16, 16));
        painter->restore();
        painter->restore();
    }

private:
    ExternalResourcesPage* m_page;
};

ExternalResourcesPage::ExternalResourcesPage(
    BaseInstance* instance, std::shared_ptr<ResourceFolderModel> model,
    QWidget* parent)
    : QMainWindow(parent),
      m_instance(instance),
      ui(new Ui::ExternalResourcesPage),
      m_model(model)
{
    ui->setupUi(this);

    ExternalResourcesPage::runningStateChanged(m_instance &&
                                               m_instance->isRunning());

    ui->actionsToolbar->insertSpacer(ui->actionViewConfigs);
    // Ses actions vivent dans l'en-tete, sur chaque ligne et dans le menu.
    ui->actionsToolbar->hide();
    ui->filterEdit->setAccessibleName(tr("Filtrer"));
    ui->filterEdit->addAction(APPLICATION->getThemedIcon("magnifyingglass"),
                              QLineEdit::LeadingPosition);
    m_header = new PageHeader(this);
    ui->headerLayout->addWidget(m_header);
    m_header->addButton(ui->actionAddItem, QStringLiteral("plus"));
    connect(m_header, &PageHeader::menuRequested, this,
            [this](const QPoint& global) {
                ShowContextMenu(ui->treeView->mapFromGlobal(global));
    });

    m_filterModel = model->createFilterProxyModel(this);
    m_filterModel->setDynamicSortFilter(true);
    m_filterModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_filterModel->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_filterModel->setSourceModel(m_model.get());
    m_filterModel->setFilterKeyColumn(-1);
    ui->treeView->setModel(m_filterModel);

    m_logos = new LogoCache("ModrinthPacks", "Content Icon Download",
                            "modrinth", LogoCache::Skip::EmptyUrl, this);
    connect(m_logos, &LogoCache::logoLoaded, this,
            [this]() { ui->treeView->viewport()->update(); });
    // Tout tient dans la colonne du nom ; les autres servent au tri et a la
    // selection.
    setupContentList(ui->treeView, 1);
    ui->treeView->setItemDelegateForColumn(1, new ContentDelegate(this));
    ui->treeView->viewport()->installEventFilter(this);
    m_empty = new EmptyState(this);
    ui->gridLayout->addWidget(m_empty, 1, 1, 1, 3, Qt::AlignCenter);
    m_empty->hide();
    // Regroupe les rafales de lignes pendant la lecture du dossier.
    auto* settle = new QTimer(this);
    settle->setSingleShot(true);
    settle->setInterval(200);
    connect(settle, &QTimer::timeout, this, [this]() {
        updateEmptyState();
        identify();
    });
    connect(m_model.get(), &ResourceFolderModel::updateFinished, settle,
            qOverload<>(&QTimer::start));
    connect(m_model.get(), &QAbstractItemModel::dataChanged, settle,
            qOverload<>(&QTimer::start));

    ui->treeView->installEventFilter(this);
    ui->treeView->sortByColumn(1, Qt::AscendingOrder);
    ui->treeView->setContextMenuPolicy(Qt::CustomContextMenu);

    // The default function names by Qt are pretty ugly, so let's just connect
    // the actions manually, to make it easier to read :)
    connect(ui->actionAddItem, &QAction::triggered, this,
            &ExternalResourcesPage::addItem);
    connect(ui->actionRemoveItem, &QAction::triggered, this,
            &ExternalResourcesPage::removeItem);
    connect(ui->actionEnableItem, &QAction::triggered, this,
            &ExternalResourcesPage::enableItem);
    connect(ui->actionDisableItem, &QAction::triggered, this,
            &ExternalResourcesPage::disableItem);
    connect(ui->actionViewConfigs, &QAction::triggered, this,
            &ExternalResourcesPage::viewConfigs);
    connect(ui->actionViewFolder, &QAction::triggered, this,
            &ExternalResourcesPage::viewFolder);

    connect(ui->treeView, &ModListView::customContextMenuRequested, this,
            &ExternalResourcesPage::ShowContextMenu);
    connect(ui->treeView, &ModListView::activated, this,
            &ExternalResourcesPage::itemActivated);

    connect(ui->filterEdit, &QLineEdit::textChanged, this,
            &ExternalResourcesPage::filterTextChanged);
    connect(m_instance, &BaseInstance::runningStatusChanged, this,
            &ExternalResourcesPage::runningStateChanged);
}

ExternalResourcesPage::~ExternalResourcesPage()
{
    delete ui;
}

QMenu* ExternalResourcesPage::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->actionsToolbar->toggleViewAction());
    return filteredMenu;
}

void ExternalResourcesPage::setupDownloadAction(const QString& tooltip,
                                                int type)
{
    m_discoverType = type;
    ui->actionDownloadItem->setToolTip(tooltip);
    ui->actionDownloadItem->setEnabled(true);
    ui->actionsToolbar->insertActionBefore(ui->actionAddItem,
                                           ui->actionDownloadItem);

    auto* discover = new QAction(
        type < 0 ? tr("Télécharger") : tr("Découvrir"), this);
    discover->setToolTip(tooltip);
    connect(discover, &QAction::triggered, this, [this]() {
        if (m_discoverType < 0)
        {
            ui->actionDownloadItem->trigger();
            return;
        }
        // La page d'instance peut se fermer en y allant : pas depuis un clic.
        const auto instance =
            APPLICATION->instances()->getInstanceById(m_instance->id());
        QTimer::singleShot(0, qApp, [instance, type = m_discoverType]() {
            APPLICATION->showDiscover(instance, type);
        });
    });
    m_header->addButton(discover, QStringLiteral("decouvrir"), true);
    updateEmptyState();
}

void ExternalResourcesPage::updateEmptyState()
{
    const bool empty = m_model->rowCount() == 0;
    const bool filtered = !empty && m_filterModel->rowCount() == 0;
    ui->treeView->setVisible(!empty && !filtered);
    m_empty->setVisible(empty || filtered);
    m_empty->setIcon(APPLICATION->getThemedIcon(
        filtered ? "magnifyingglass" : "puzzlepiece-extension"));
    m_empty->setTitle(filtered ? tr("Aucun résultat") : tr("Rien ici"));
    m_empty->setSubtitle(
        filtered ? tr("Aucun nom ne contient ce texte.")
                 : tr("Ajoute du contenu depuis Découvrir, ou dépose un "
                      "fichier dans cette fenêtre."));
}

void ExternalResourcesPage::identify()
{
    if (!isVisible())
    {
        return;
    }
    QStringList files;
    for (int row = 0; row < m_model->rowCount(); ++row)
    {
        auto& resource = m_model->at(row);
        const QString path = resource.fileinfo().absoluteFilePath();
        const auto* mod = dynamic_cast<const Mod*>(&resource);
        if (resource.type() != ResourceType::FOLDER &&
            !m_projects.contains(path) &&
            (!mod || (mod->isResolved() && mod->details().icon.isNull())))
        {
            files.append(path);
        }
    }
    if (files.isEmpty())
    {
        return;
    }
    ModrinthFiles::identify(
        files, this, [this](const ModrinthFiles::Projects& projects) {
            m_projects.insert(projects);
            ui->treeView->viewport()->update();
        });
}

void ExternalResourcesPage::openProject()
{
    const auto index = m_filterModel->mapToSource(ui->treeView->currentIndex());
    if (!index.isValid())
    {
        return;
    }
    const auto& resource = m_model->at(index.row());
    const auto* mod = dynamic_cast<const Mod*>(&resource);
    const auto project =
        m_projects.value(resource.fileinfo().absoluteFilePath());
    const QUrl url(mod && !mod->homeurl().isEmpty() ? mod->homeurl()
                   : project.id.isEmpty()
                       ? QString()
                       : "https://modrinth.com/project/" + project.id);
    if (url.scheme() == "https" || url.scheme() == "http")
    {
        DesktopServices::openUrl(url);
    }
}

void ExternalResourcesPage::ShowContextMenu(const QPoint& pos)
{
    auto menu = ui->actionsToolbar->createContextMenu(this, tr("Context menu"));
    if (menu->actions().contains(ui->actionUpdateItem))
    {
        menu->insertAction(ui->actionUpdateItem, ui->actionDisableUpdates);
    }
    if (ui->treeView->currentIndex().isValid())
    {
        menu->addAction(tr("Page du projet"), this,
                        &ExternalResourcesPage::openProject);
    }
    menu->exec(ui->treeView->mapToGlobal(pos));
    delete menu;
}

void ExternalResourcesPage::openedImpl()
{
    m_model->startWatching();
    updateEmptyState();
}

void ExternalResourcesPage::closedImpl()
{
    m_model->stopWatching();
}

void ExternalResourcesPage::retranslate()
{
    ui->retranslateUi(this);
}

void ExternalResourcesPage::itemActivated(const QModelIndex&)
{
    if (!m_controlsEnabled)
    {
        return;
    }

    auto selection = m_filterModel->mapSelectionToSource(
        ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::TOGGLE);
}

void ExternalResourcesPage::filterTextChanged(const QString& newContents)
{
    m_viewFilter = newContents;
    m_filterModel->setFilterRegularExpression(m_viewFilter);
    updateEmptyState();
}

void ExternalResourcesPage::runningStateChanged(bool running)
{
    if (m_controlsEnabled == !running)
    {
        return;
    }

    m_controlsEnabled = !running;
    ui->actionAddItem->setEnabled(m_controlsEnabled);
    ui->actionDisableItem->setEnabled(m_controlsEnabled);
    ui->actionEnableItem->setEnabled(m_controlsEnabled);
    ui->actionRemoveItem->setEnabled(m_controlsEnabled);
    ui->treeView->viewport()->update();
}

bool ExternalResourcesPage::shouldDisplay() const
{
    return true;
}

bool ExternalResourcesPage::listFilter(QKeyEvent* keyEvent)
{
    switch (keyEvent->key())
    {
        case Qt::Key_Delete:
            removeItem();
            return true;
        case Qt::Key_Plus:
            addItem();
            return true;
        default:
            break;
    }
    return QWidget::eventFilter(ui->treeView, keyEvent);
}

bool ExternalResourcesPage::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == ui->treeView->viewport())
    {
        if (ev->type() == QEvent::MouseMove)
        {
            ui->treeView->viewport()->update();
        }
        if (ev->type() != QEvent::MouseButtonPress &&
            ev->type() != QEvent::MouseButtonDblClick &&
            ev->type() != QEvent::MouseButtonRelease)
        {
            return QMainWindow::eventFilter(obj, ev);
        }
        const auto* mouse = static_cast<QMouseEvent*>(ev);
        const auto index = ui->treeView->indexAt(mouse->pos());
        const QRect row = ui->treeView->visualRect(index);
        const bool toggle = switchRect(row).contains(mouse->pos());
        const bool trash = trashRect(row).contains(mouse->pos());
        if (mouse->button() != Qt::LeftButton || !index.isValid() ||
            (!toggle && !trash))
        {
            return QMainWindow::eventFilter(obj, ev);
        }
        if (ev->type() == QEvent::MouseButtonRelease && m_controlsEnabled)
        {
            if (toggle)
            {
                const auto source = m_filterModel->mapToSource(index);
                m_model->setResourceEnabled({ source.siblingAtColumn(0) },
                                            EnableAction::TOGGLE);
            }
            else
            {
                ui->treeView->setCurrentIndex(index);
                ui->actionRemoveItem->trigger();
            }
        }
        // Ni selection ni double-clic sur ces deux commandes.
        return true;
    }
    if (ev->type() != QEvent::KeyPress)
    {
        return QWidget::eventFilter(obj, ev);
    }

    QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
    if (obj == ui->treeView)
    {
        return listFilter(keyEvent);
    }

    return QWidget::eventFilter(obj, ev);
}

void ExternalResourcesPage::addItem()
{
    if (!m_controlsEnabled)
    {
        return;
    }

    auto list = GuiUtil::BrowseForFiles(
        helpPage(),
        tr("Select %1",
           "Select whatever type of files the page contains. Example: 'Loader "
           "Mods'")
            .arg(displayName()),
        m_fileSelectionFilter.arg(displayName()),
        APPLICATION->settings()->get("CentralModsDir").toString(),
        this->parentWidget());

    if (!list.isEmpty())
    {
        for (const auto& filename : std::as_const(list))
        {
            m_model->installResource(filename);
        }
    }
}

bool ExternalResourcesPage::confirmRemoval()
{
    const auto rows = ui->treeView->selectionModel()->selectedRows();
    if (!m_controlsEnabled || rows.isEmpty())
    {
        return false;
    }
    const QString what =
        rows.size() == 1
            ? m_model->at(m_filterModel->mapToSource(rows.first()).row()).name()
            : tr("ces %1 éléments").arg(rows.size());
    return CustomMessageBox::destructive(
               this, tr("Supprimer"),
               tr("Supprimer %1 de cette instance ? Le fichier sera effacé.")
                   .arg(what),
               tr("Supprimer"))
               ->exec() == QMessageBox::Yes;
}

void ExternalResourcesPage::removeItem()
{
    if (!confirmRemoval())
    {
        return;
    }

    auto selection = m_filterModel->mapSelectionToSource(
        ui->treeView->selectionModel()->selection());
    m_model->deleteResources(selection.indexes());
}

void ExternalResourcesPage::enableItem()
{
    if (!m_controlsEnabled)
    {
        return;
    }

    auto selection = m_filterModel->mapSelectionToSource(
        ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::ENABLE);
}

void ExternalResourcesPage::disableItem()
{
    if (!m_controlsEnabled)
    {
        return;
    }

    auto selection = m_filterModel->mapSelectionToSource(
        ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::DISABLE);
}

void ExternalResourcesPage::viewConfigs()
{
    DesktopServices::openPath(m_instance->instanceConfigFolder(), true);
}

void ExternalResourcesPage::viewFolder()
{
    DesktopServices::openPath(m_model->dir().absolutePath(), true);
}

#include "moc_ExternalResourcesPage.cpp"
