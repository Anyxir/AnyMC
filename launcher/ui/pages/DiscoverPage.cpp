#include "DiscoverPage.h"

#include "Application.h"
#include "InstanceImportTask.h"
#include "InstanceList.h"
#include "Json.h"
#include "ModDownloadTask.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "modplatform/ResolveDependenciesTask.h"
#include "modplatform/modrinth/ModrinthFiles.h"
#include "modplatform/modrinth/ModrinthPackIndex.h"
#include "modplatform/modrinth/ModrinthPackManifest.h"
#include "net/Download.h"
#include "tasks/ConcurrentTask.h"
#include "ui/instanceview/InstanceMeta.h"
#include "ui/pages/modplatform/LogoCache.h"
#include "ui/widgets/ContentRow.h"
#include "ui/Motion.h"
#include "ui/widgets/EmptyState.h"
#include "ui/widgets/GlassTabs.h"

#include "DesktopServices.h"

#include <QAction>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
constexpr int kPageSize = 25;
constexpr int kRowHeight = ContentRow::kHeight;
constexpr QSize kButtonSize(104, 32);

enum Role
{
    PackRole = Qt::UserRole + 1,
    DownloadsRole,
    StateRole,
};

enum State
{
    Available,
    Installing,
    Installed,
};

QRect buttonRect(const QRect& row)
{
    return QRect(row.right() - 14 - kButtonSize.width(),
                 row.center().y() - kButtonSize.height() / 2,
                 kButtonSize.width(), kButtonSize.height());
}

QString buttonText(int state)
{
    switch (state)
    {
        case Installing:
            return DiscoverPage::tr("En cours...");
        case Installed:
            return DiscoverPage::tr("Installé");
        default:
            return DiscoverPage::tr("Installer");
    }
}

/*! Les mods de l'onglet Essentiels, par identifiant Modrinth. */
const QHash<QString, const char*>& essentials()
{
    static const QHash<QString, const char*> list{
        { "PE656UHx", QT_TRANSLATE_NOOP("DiscoverPage",
              "Images par seconde, coordonnées, armure : affiche les infos que "
              "tu veux à l'écran.") },
        { "mOgUt4GM", QT_TRANSLATE_NOOP("DiscoverPage",
              "Ajoute un bouton Mods dans le jeu pour voir et régler tes "
              "mods.") },
        { "9eGKb6K1", QT_TRANSLATE_NOOP("DiscoverPage",
              "Parle avec les joueurs proches. Le serveur ou l'hôte doit "
              "l'avoir aussi.") },
        { "fB1gJLGX", QT_TRANSLATE_NOOP("DiscoverPage",
              "Ouvre ton monde à tes amis par internet, même avec un compte "
              "hors ligne.") },
        { "TsLS8Py5", QT_TRANSLATE_NOOP("DiscoverPage",
              "Montre le skin choisi dans la page Skins, même avec un compte "
              "hors ligne.") },
    };
    return list;
}

class ProjectDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem&,
                   const QModelIndex&) const override
    {
        return QSize(200, kRowHeight);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        const auto pack =
            index.data(PackRole).value<ModPlatform::IndexedPack>();
        const int state = index.data(StateRole).toInt();
        const QRect button = buttonRect(option.rect);
        const QString author =
            pack.authors.isEmpty() ? QString() : pack.authors.first().name;

        ContentRow row;
        row.title = pack.name;
        row.meta = DiscoverPage::tr("par %1").arg(author) +
                   QStringLiteral("  ·  ") +
                   index.data(DownloadsRole).toString();
        row.description = pack.description;
        row.icon = index.data(Qt::DecorationRole)
                       .value<QIcon>()
                       .pixmap(QSize(48, 48),
                               painter->device()->devicePixelRatioF());
        painter->save();
        if (auto* motion = ListMotion::of(option))
        {
            motion->enter(painter, option.rect);
        }
        row.paint(painter, option, button.left());

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        QFont body = option.font;
        body.setPointSizeF(10);
        const auto* view = qobject_cast<const QAbstractItemView*>(option.widget);
        const bool over =
            (option.state & QStyle::State_MouseOver) && view &&
            button.contains(view->viewport()->mapFromGlobal(QCursor::pos()));
        const QRectF pill = QRectF(button).adjusted(0.5, 0.5, -0.5, -0.5);
        body.setWeight(QFont::DemiBold);
        painter->setFont(body);
        if (state == Available)
        {
            painter->setPen(QColor(0xdc, 0xb7, 0x5f));
            painter->setBrush(over ? QColor(0xdc, 0xb7, 0x5f)
                                   : QColor(0xdc, 0xb7, 0x5f, 26));
            painter->drawRoundedRect(pill, 16, 16);
            painter->setPen(over ? QColor(0x1c, 0x15, 0x07)
                                 : QColor(0xf0, 0xd5, 0x8e));
        }
        else
        {
            painter->setPen(state == Installed ? QColor(0x9c, 0xcf, 0x7f)
                                               : QColor(0xc9, 0xc0, 0xb0));
        }
        painter->drawText(button, Qt::AlignCenter, buttonText(state));
        painter->restore();
        painter->restore();
    }
};
}  // namespace


DiscoverPage::DiscoverPage(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("discoverPage"));
    auto* root = new QVBoxLayout(this);
    // Le verre des onglets porte sa marge d'ombre : le reste s'aligne dessus.
    constexpr int kInset = GlassPanel::kShadow;
    root->setContentsMargins(16 - kInset, 8, 28, 24);
    root->setSpacing(4);

    auto* title = new QLabel(tr("Découvrir"), this);
    title->setObjectName(QStringLiteral("sectionTitle"));
    title->setContentsMargins(kInset, 0, 0, 0);
    root->addWidget(title);

    auto* target = new QHBoxLayout;
    target->setContentsMargins(kInset, 4, 0, 0);
    target->setSpacing(10);
    m_targetLabel = new QLabel(this);
    m_targetLabel->setObjectName(QStringLiteral("sectionSubtitle"));
    target->addWidget(m_targetLabel);
    m_target = new QComboBox(this);
    m_target->setAccessibleName(tr("Instance à compléter"));
    m_target->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_target->setMaximumWidth(360);
    target->addWidget(m_target);
    target->addStretch(1);
    root->addLayout(target);

    m_tabs = new GlassTabs({ tr("Mods"), tr("Modpacks"),
                             tr("Packs de ressources"), tr("Shaders"),
                             tr("Essentiels") },
                           this);
    root->addWidget(m_tabs);

    auto* filters = new QHBoxLayout;
    filters->setContentsMargins(kInset, 0, 0, 8);
    filters->setSpacing(10);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Rechercher sur Modrinth"));
    m_search->setAccessibleName(tr("Rechercher sur Modrinth"));
    m_search->setClearButtonEnabled(true);
    m_search->addAction(APPLICATION->getThemedIcon("magnifyingglass"),
                        QLineEdit::LeadingPosition);
    filters->addWidget(m_search, 1);
    m_sort = new QComboBox(this);
    m_sort->setAccessibleName(tr("Trier par"));
    m_sort->addItem(tr("Pertinence"), "relevance");
    m_sort->addItem(tr("Plus téléchargés"), "downloads");
    m_sort->addItem(tr("Nouveautés"), "newest");
    m_sort->addItem(tr("Mis à jour"), "updated");
    filters->addWidget(m_sort);
    root->addLayout(filters);

    auto* surface = new QFrame(this);
    surface->setObjectName(QStringLiteral("contentSurface"));
    auto* surfaceBox = new QVBoxLayout(surface);
    surfaceBox->setContentsMargins(8, 8, 8, 8);
    m_list = new QListWidget(surface);
    m_list->setObjectName(QStringLiteral("discoverList"));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setUniformItemSizes(true);
    m_list->setMouseTracking(true);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setItemDelegate(new ProjectDelegate(m_list));
    m_list->setAccessibleName(tr("Résultats Modrinth"));
    m_list->setContextMenuPolicy(Qt::ActionsContextMenu);
    auto* open = new QAction(tr("Ouvrir sur Modrinth"), m_list);
    m_list->addAction(open);
    connect(open, &QAction::triggered, this, [this]() {
        if (auto* item = m_list->currentItem())
        {
            DesktopServices::openUrl(QUrl(item->data(PackRole)
                                              .value<ModPlatform::IndexedPack>()
                                              .websiteUrl));
        }
    });
    surfaceBox->addWidget(m_list);
    m_state = new EmptyState(surface);
    surfaceBox->addWidget(m_state, 0, Qt::AlignCenter);
    m_state->hide();
    auto* surfaceRow = new QHBoxLayout;
    surfaceRow->setContentsMargins(kInset, 0, 0, 0);
    surfaceRow->addWidget(surface);
    root->addLayout(surfaceRow, 1);

    m_logos = new LogoCache("ModrinthPacks", "Discover Icon Download",
                            "modrinth", LogoCache::Skip::EmptyUrl, this);
    connect(m_logos, &LogoCache::logoLoaded, this, [this](const QString& name) {
        for (int i = 0; i < m_list->count(); ++i)
        {
            auto* item = m_list->item(i);
            const auto pack =
                item->data(PackRole).value<ModPlatform::IndexedPack>();
            if (pack.logoName == name)
            {
                item->setIcon(m_logos->icon(name, pack.logoUrl));
            }
        }
    });

    m_typing = new QTimer(this);
    m_typing->setSingleShot(true);
    m_typing->setInterval(350);
    connect(m_typing, &QTimer::timeout, this, &DiscoverPage::search);
    connect(m_search, &QLineEdit::textChanged, m_typing,
            qOverload<>(&QTimer::start));
    connect(m_search, &QLineEdit::returnPressed, this, &DiscoverPage::search);
    connect(m_sort, &QComboBox::currentIndexChanged, this,
            &DiscoverPage::search);
    connect(m_tabs, &GlassTabs::activated, this, [this]() {
        updateControls();
        search();
        findInstalled();
    });
    connect(m_target, &QComboBox::activated, this,
            &DiscoverPage::instanceChanged);
    connect(m_list->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this](int value) {
                if (value > m_list->verticalScrollBar()->maximum() -
                                4 * kRowHeight)
                {
                    fetchPage();
                }
            });
    // Entrée installe ; à la souris, seul le bouton de la ligne le fait.
    m_list->installEventFilter(this);
    m_list->viewport()->installEventFilter(this);
}

bool DiscoverPage::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_list->viewport())
    {
        if (event->type() == QEvent::MouseMove)
        {
            m_list->viewport()->update();
        }
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            auto* item = m_list->itemAt(mouse->pos());
            if (item && mouse->button() == Qt::LeftButton &&
                buttonRect(m_list->visualItemRect(item)).contains(mouse->pos()))
            {
                install(item);
            }
        }
    }
    else if (watched == m_list && event->type() == QEvent::KeyPress)
    {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if ((key == Qt::Key_Return || key == Qt::Key_Enter) &&
            m_list->currentItem())
        {
            install(m_list->currentItem());
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void DiscoverPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    refillInstances();
}

void DiscoverPage::openFor(const InstancePtr& instance,
                           ModAPI::ResourceType type)
{
    m_instance = instance;
    m_search->clear();
    m_tabs->setCurrentIndex(type == ModAPI::ResourcePack ? ResourcePacks
                            : type == ModAPI::ShaderPack ? Shaders
                                                         : Mods);
    // Cachee, la page se remplit en s'affichant.
    if (isVisible())
    {
        refillInstances();
    }
}

void DiscoverPage::refillInstances()
{
    const QString wanted =
        m_instance ? m_instance->id()
                   : APPLICATION->settings()->get("SelectedInstance").toString();
    m_target->clear();
    auto instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i)
    {
        const auto instance = instances->at(i);
        if (dynamic_cast<MinecraftInstance*>(instance.get()))
        {
            m_target->addItem(instance->name(), instance->id());
        }
    }
    m_target->setCurrentIndex(qMax(0, m_target->findData(wanted)));
    if (m_target->count() == 0)
    {
        m_target->setCurrentIndex(-1);
    }
    instanceChanged();
}

void DiscoverPage::instanceChanged()
{
    const auto instance =
        APPLICATION->instances()->getInstanceById(m_target->currentData().toString());
    // Sa version ou son chargeur ont pu changer : la recherche repart toujours.
    m_instance = instance;
    if (m_instance)
    {
        // Leurs metadonnees servent a ne pas reinstaller une dependance.
        minecraft()->loaderModList()->update();
    }
    updateControls();
    search();
    findInstalled();
}

void DiscoverPage::updateControls()
{
    const bool modpacks = m_tabs->currentIndex() == Modpacks;
    m_target->setVisible(!modpacks && m_instance);
    const bool essential = m_tabs->currentIndex() == Essentials;
    m_search->setVisible(!essential);
    m_sort->setVisible(!essential);
    m_targetLabel->setText(
        modpacks       ? tr("Un modpack crée une nouvelle instance.")
        : m_instance   ? tr("Seulement ce qui est compatible avec")
                       : tr("Crée d'abord une instance pour y ajouter des mods."));
}

MinecraftInstance* DiscoverPage::minecraft() const
{
    return static_cast<MinecraftInstance*>(m_instance.get());
}

ModAPI::ResourceType DiscoverPage::resourceType() const
{
    switch (m_tabs->currentIndex())
    {
        case ResourcePacks:
            return ModAPI::ResourcePack;
        case Shaders:
            return ModAPI::ShaderPack;
        default:
            return ModAPI::Mod;
    }
}

std::shared_ptr<ResourceFolderModel> DiscoverPage::folder() const
{
    switch (m_tabs->currentIndex())
    {
        case ResourcePacks:
            return minecraft()->resourcePackList();
        case Shaders:
            return minecraft()->shaderPackList();
        default:
            return minecraft()->loaderModList();
    }
}

QString DiscoverPage::stateKey(const ModPlatform::IndexedPack& pack) const
{
    const QString owner = m_tabs->currentIndex() == Modpacks || !m_instance
                              ? QString()
                              : m_instance->id();
    return owner + QLatin1Char('/') + pack.addonId.toString();
}

void DiscoverPage::refreshStates()
{
    for (int i = 0; i < m_list->count(); ++i)
    {
        auto* item = m_list->item(i);
        const auto pack =
            item->data(PackRole).value<ModPlatform::IndexedPack>();
        const QString key = stateKey(pack);
        const int state = m_installing.contains(key) ? Installing
                          : m_installed.contains(key)  ? Installed
                                                       : Available;
        item->setData(StateRole, state);
        item->setData(Qt::AccessibleTextRole,
                      pack.name + QStringLiteral(", ") + buttonText(state));
    }
}

void DiscoverPage::findInstalled()
{
    if (!m_instance || m_tabs->currentIndex() == Modpacks)
    {
        return;
    }
    QStringList files;
    const auto target = folder();
    for (const auto& file : target->dir().entryInfoList(QDir::Files))
    {
        files.append(file.absoluteFilePath());
    }
    ModrinthFiles::identify(
        files, this,
        [this, owner = m_instance->id()](const ModrinthFiles::Projects& found) {
            // Un fichier efface depuis la derniere fois n'est plus installe.
            m_installed.removeIf([&owner](const QString& key) {
                return key.startsWith(owner + QLatin1Char('/'));
            });
            for (const auto& project : found)
            {
                m_installed.insert(owner + QLatin1Char('/') + project.id);
            }
            refreshStates();
        });
}

void DiscoverPage::showState(const QString& icon, const QString& title,
                             const QString& subtitle)
{
    m_list->hide();
    m_state->setIcon(APPLICATION->getThemedIcon(icon));
    m_state->setTitle(title);
    m_state->setSubtitle(subtitle);
    m_state->clearAction();
    m_state->show();
}

void DiscoverPage::search()
{
    m_typing->stop();
    ++m_generation;
    m_loading = false;
    m_exhausted = false;
    if (m_job && m_job->isRunning())
    {
        m_job->abort();
    }
    m_list->clear();

    if (m_tabs->currentIndex() != Modpacks)
    {
        if (!m_instance)
        {
            showState("instances", tr("Aucune instance"),
                      tr("Crée une instance dans Jouer, ou pars d'un modpack."));
            return;
        }
        if (resourceType() == ModAPI::Mod &&
            minecraft()->getPackProfile()->getModLoaders() ==
                ModAPI::Unspecified)
        {
            showState("telecharger", tr("Pas de chargeur de mods"),
                      tr("%1 est en version vanilla. Installe Fabric, Forge, "
                         "NeoForge ou Quilt pour y mettre des mods.")
                          .arg(m_instance->name()));
            connect(m_state->setAction(tr("Choisir un chargeur")),
                    &QPushButton::clicked, this, [this]() {
                        APPLICATION->showInstanceWindow(m_instance, "version");
                    });
            return;
        }
    }
    fetchPage();
}

void DiscoverPage::fetchPage()
{
    if (m_loading || m_exhausted)
    {
        return;
    }
    m_loading = true;
    const int offset = m_list->count();
    const int tab = m_tabs->currentIndex();
    const QString text =
        tab == Essentials ? QString() : m_search->text().trimmed();
    const QString sort = m_sort->currentData().toString();
    auto response = std::make_shared<QByteArray>();

    if (tab == Modpacks || tab == Essentials)
    {
        QString facets = QStringLiteral("[[\"project_type:modpack\"]]");
        if (tab == Essentials)
        {
            auto profile = minecraft()->getPackProfile();
            facets =
                QStringLiteral("[[\"project_id:%1\"],[\"versions:%2\"],"
                               "[\"categories:%3\"]]")
                    .arg(QStringList(essentials().keys())
                             .join("\",\"project_id:"),
                         profile->getComponentVersion("net.minecraft"),
                         ModrinthAPI::getModLoaderStrings(
                             profile->getModLoaders())
                             .join("\",\"categories:"));
        }
        const QString url =
            QStringLiteral("%1/search?offset=%2&limit=%3&query=%4&index=%5"
                           "&facets=%6")
                .arg(m_api.apiRoot())
                .arg(offset)
                .arg(kPageSize)
                .arg(QString::fromUtf8(QUrl::toPercentEncoding(text)), sort,
                     facets);
        m_job = new NetJob("Discover::Search", APPLICATION->network());
        m_job->addNetAction(
            Net::Download::makeByteArray(QUrl(url), response.get()));
    }
    else
    {
        auto profile = minecraft()->getPackProfile();
        m_job = m_api.searchMods(
            { offset, text, sort, profile->getModLoaders(),
              { Version(profile->getComponentVersion("net.minecraft")) },
              resourceType() },
            response.get(), "Discover");
    }

    if (offset == 0)
    {
        showState("decouvrir", tr("Recherche en cours..."), QString());
    }
    const int generation = m_generation;
    connect(m_job.get(), &NetJob::succeeded, this,
            [this, generation, response]() {
                if (generation == m_generation)
                {
                    m_loading = false;
                    showResults(*response);
                }
            });
    connect(m_job.get(), &NetJob::failed, this, [this, generation]() {
        if (generation != m_generation)
        {
            return;
        }
        m_loading = false;
        if (m_list->count() > 0)
        {
            // La suite n'est pas arrivée : ce qui est affiché reste utilisable.
            emit failed(tr("Impossible de charger la suite des résultats."));
            return;
        }
        showState("decouvrir", tr("Modrinth ne répond pas"),
                  tr("Vérifie ta connexion internet, puis réessaie."));
        connect(m_state->setAction(tr("Réessayer")), &QPushButton::clicked,
                this, &DiscoverPage::search);
    });
    m_job->start();
}

void DiscoverPage::showResults(const QByteArray& response)
{
    const auto hits = QJsonDocument::fromJson(response).object().value("hits");
    const auto array = hits.toArray();
    m_exhausted = array.size() < kPageSize;
    for (const auto& value : array)
    {
        auto object = value.toObject();
        ModPlatform::IndexedPack pack;
        try
        {
            Modrinth::loadIndexedPack(pack, object, resourceType(), &m_api);
        }
        catch (const JSONValidationError& error)
        {
            qWarning() << "Discover: skipped a result:" << error.cause();
            continue;
        }
        if (m_tabs->currentIndex() == Essentials)
        {
            pack.description = tr(essentials().value(pack.addonId.toString()));
        }
        auto* item = new QListWidgetItem;
        item->setData(PackRole, QVariant::fromValue(pack));
        item->setData(DownloadsRole,
                      tr("%1 téléchargements")
                          .arg(QLocale().toString(
                              qint64(object.value("downloads").toDouble()))));
        item->setIcon(m_logos->icon(pack.logoName, pack.logoUrl));
        m_list->addItem(item);
    }
    refreshStates();

    if (m_list->count() == 0)
    {
        showState("magnifyingglass", tr("Aucun résultat"),
                  m_tabs->currentIndex() == Essentials
                      ? tr("Aucun de ces mods n'existe pour cette version de "
                           "Minecraft et ce chargeur.")
                      : tr("Essaie un autre mot, ou une autre catégorie."));
        return;
    }
    m_state->hide();
    m_list->show();
    if (!m_list->currentItem())
    {
        m_list->setCurrentRow(0);
    }
}

void DiscoverPage::installFailed(const QString& key, const QString& message)
{
    m_installing.remove(key);
    refreshStates();
    emit failed(message);
}

void DiscoverPage::install(QListWidgetItem* item)
{
    if (item->data(StateRole).toInt() != Available)
    {
        return;
    }
    const auto pack = item->data(PackRole).value<ModPlatform::IndexedPack>();
    m_installing.insert(stateKey(pack));
    refreshStates();
    if (m_tabs->currentIndex() == Modpacks)
    {
        installModpack(pack);
    }
    else
    {
        installProject(pack);
    }
}

void DiscoverPage::installModpack(const ModPlatform::IndexedPack& pack)
{
    const QString key = stateKey(pack);
    auto response = std::make_shared<QByteArray>();
    NetJob::Ptr job(new NetJob("Discover::ModpackVersions",
                               APPLICATION->network()));
    job->addNetAction(Net::Download::makeByteArray(
        QUrl(QStringLiteral("%1/project/%2/version")
                 .arg(m_api.apiRoot(), pack.addonId.toString())),
        response.get()));
    m_versionJobs.insert(key, job);
    connect(job.get(), &NetJob::succeeded, this, [this, key, pack, response]() {
        Modrinth::Modpack modpack;
        try
        {
            auto document = QJsonDocument::fromJson(*response);
            Modrinth::loadIndexedVersions(modpack, document);
        }
        catch (const JSONValidationError& error)
        {
            qWarning() << "Discover: bad modpack versions:" << error.cause();
        }
        if (modpack.versions.isEmpty())
        {
            installFailed(key,
                          tr("%1 n'a aucune version à installer.").arg(pack.name));
            return;
        }
        m_installing.remove(key);
        refreshStates();
        const auto& version = modpack.versions.first();
        auto* task = new InstanceImportTask(version.download_url, this);
        task->setModrinthSource(m_api.source(), pack.addonId.toString());
        InstanceName name(pack.name, version.version);
        task->InstanceName::setName(name);
        emit modpackRequested(pack.logoName,
                              m_logos->path(pack.logoName, pack.logoUrl), task);
    });
    connect(job.get(), &NetJob::failed, this, [this, key, pack]() {
        installFailed(key, tr("Impossible de télécharger %1. Vérifie ta "
                              "connexion et réessaie.")
                               .arg(pack.name));
    });
    connect(job.get(), &NetJob::finished, this,
            [this, key]() { m_versionJobs.remove(key); },
            Qt::QueuedConnection);
    job->start();
}

void DiscoverPage::installProject(const ModPlatform::IndexedPack& pack)
{
    // L'utilisateur peut changer d'instance ou d'onglet pendant le
    // téléchargement : tout est figé ici.
    const QString key = stateKey(pack);
    const auto instance = m_instance;
    const auto target = folder();
    const auto type = resourceType();
    auto profile = minecraft()->getPackProfile();
    auto response = std::make_shared<QByteArray>();
    auto job = m_api.getVersions(
        { pack.addonId.toString(),
          { Version(profile->getComponentVersion("net.minecraft")) },
          profile->getModLoaders(), type },
        response.get());
    m_versionJobs.insert(key, job);

    connect(job.get(), &NetJob::succeeded, this, [=]() {
        auto found = pack;
        auto array = QJsonDocument::fromJson(*response).array();
        try
        {
            Modrinth::loadIndexedPackVersions(
                found, array, APPLICATION->network(), instance.get());
        }
        catch (const JSONValidationError& error)
        {
            qWarning() << "Discover: bad versions:" << error.cause();
        }
        if (found.versions.isEmpty())
        {
            installFailed(key, tr("%1 n'a aucune version compatible avec %2.")
                                   .arg(pack.name, instance->name()));
            return;
        }
        const auto version = found.versions.first();
        if (type != ModAPI::Mod)
        {
            download({ { found, version } }, instance, target, false, key);
            return;
        }

        const bool indexed =
            !APPLICATION->settings()->get("ModMetadataDisabled").toBool();
        // Les mods poses a la main comptent aussi comme installes.
        QStringList installed;
        for (const auto& present : std::as_const(m_installed))
        {
            if (present.startsWith(instance->id() + QLatin1Char('/')))
            {
                installed.append(present.section(QLatin1Char('/'), -1));
            }
        }
        auto* resolve = new ResolveDependenciesTask(
            { { found, version } }, instance.get(),
            static_cast<ModFolderModel*>(target.get())->allMods(), installed);
        connect(resolve, &Task::succeeded, this, [=]() {
            QList<QPair<ModPlatform::IndexedPack, ModPlatform::IndexedVersion>>
                files{ { found, version } };
            for (const auto& dependency : resolve->resolved())
            {
                files.append({ dependency.pack, dependency.version });
            }
            QStringList missing;
            for (const auto& dependency : resolve->unresolved())
            {
                missing.append(dependency.name);
            }
            if (!missing.isEmpty())
            {
                emit failed(tr("%1 a aussi besoin de : %2. À installer à la main.")
                                .arg(pack.name, missing.join(", ")));
            }
            download(files, instance, target, indexed, key);
        });
        connect(resolve, &Task::failed, this, [=](const QString& reason) {
            installFailed(key, reason);
        });
        connect(resolve, &Task::finished, resolve, &QObject::deleteLater);
        resolve->start();
    });
    connect(job.get(), &NetJob::failed, this, [this, key, pack]() {
        installFailed(key, tr("Impossible de télécharger %1. Vérifie ta "
                              "connexion et réessaie.")
                               .arg(pack.name));
    });
    connect(job.get(), &NetJob::finished, this,
            [this, key]() { m_versionJobs.remove(key); },
            Qt::QueuedConnection);
    job->start();
}

void DiscoverPage::download(
    const QList<QPair<ModPlatform::IndexedPack, ModPlatform::IndexedVersion>>&
        files,
    const InstancePtr& instance,
    const std::shared_ptr<ResourceFolderModel>& folder, bool indexed,
    const QString& key)
{
    auto* tasks = new ConcurrentTask(nullptr, tr("Installation"));
    for (const auto& [pack, version] : files)
    {
        tasks->addTask(
            Task::Ptr(new ModDownloadTask(pack, version, folder, indexed)));
    }
    connect(tasks, &Task::succeeded, this, [this, key, folder, instance]() {
        m_installed.insert(key);
        folder->update();
        findInstalled();
    });
    connect(tasks, &Task::finished, this, [this, key]() {
        m_installing.remove(key);
        refreshStates();
    });
    const QString& name = files.first().first.name;
    emit taskRequested(tasks,
                       files.size() == 1
                           ? tr("%1 dans %2").arg(name, instance->name())
                           : tr("%1 et %n dépendance(s) dans %2", nullptr,
                                int(files.size()) - 1)
                                 .arg(name, instance->name()));
}

#include "moc_DiscoverPage.cpp"
