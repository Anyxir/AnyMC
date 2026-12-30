#include "ProfilesPage.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QStyledItemDelegate>
#include <QUrlQuery>

#include <memory>

#include "Version.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "modplatform/modrinth/ProfileInstanceTask.h"
#include "net/Download.h"
#include "net/NetJob.h"
#include "ui/Motion.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/widgets/ContentRow.h"

namespace
{
struct Profile
{
    const char* icon;
    const char* name;
    const char* mods;
    const char* description;
    QStringList projects;
};

// Identifiants Modrinth, dans l'ordre des noms affiches.
const QStringList kFast{ "AANobbMI", "gvQqBUqZ", "uXXizFIs", "NNAgCjsB",
                         "5ZwdcRci", "mOgUt4GM" };

const QList<Profile>& profiles()
{
    static const QList<Profile> list{
        { "rapide", QT_TRANSLATE_NOOP("ProfilesPage", "Performance"),
          "Sodium, Lithium, FerriteCore, Entity Culling, ImmediatelyFast",
          QT_TRANSLATE_NOOP("ProfilesPage",
                            "Le plus d'images par seconde, sans changer le "
                            "jeu."),
          kFast },
        { "paintpalette", QT_TRANSLATE_NOOP("ProfilesPage", "Beaux graphismes"),
          "Iris, Complementary, LambDynamicLights",
          QT_TRANSLATE_NOOP("ProfilesPage",
                            "Shaders et lumières dynamiques, avec les mods de "
                            "performance."),
          kFast + QStringList{ "YL57xq9U", "HVnmMxH1", "yBW8D80W" } },
        { "house", QT_TRANSLATE_NOOP("ProfilesPage", "Survie confort"),
          "Simple HUD, AppleSkin, Jade, Mouse Tweaks, Xaero's Minimap",
          QT_TRANSLATE_NOOP("ProfilesPage",
                            "Infos à l'écran, mini-carte et inventaire plus "
                            "pratique."),
          kFast + QStringList{ "PE656UHx", "EsAfCjCV", "nvQzSEkH", "aC3cM3Vq",
                               "1bokaNcj" } },
        { "person-2", QT_TRANSLATE_NOOP("ProfilesPage", "Entre amis"),
          "Simple Voice Chat, e4all, SkinsRestorer, Simple HUD",
          QT_TRANSLATE_NOOP("ProfilesPage",
                            "Ouvre ton monde à tes amis, avec la voix et les "
                            "skins."),
          kFast + QStringList{ "9eGKb6K1", "fB1gJLGX", "TsLS8Py5",
                               "PE656UHx" } },
    };
    return list;
}

class ProfileDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem&,
                   const QModelIndex&) const override
    {
        return QSize(200, ContentRow::kHeight);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        const auto& profile = profiles().at(index.row());
        ContentRow row;
        row.title = index.data().toString();
        row.meta = QString::fromUtf8(profile.mods);
        row.description = ProfilesPage::tr(profile.description);
        row.icon = index.data(Qt::DecorationRole)
                       .value<QIcon>()
                       .pixmap(QSize(32, 32),
                               painter->device()->devicePixelRatioF());
        painter->save();
        if (auto* motion = ListMotion::of(option))
        {
            motion->enter(painter, option.rect);
        }
        row.paint(painter, option, option.rect.right() - 12);
        painter->restore();
    }
};
}  // namespace

ProfilesPage::ProfilesPage(NewInstanceDialog* dialog, QWidget* parent)
    : QWidget(parent), m_dialog(dialog)
{
    auto* box = new QVBoxLayout(this);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(10);
    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("discoverList"));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setItemDelegate(new ProfileDelegate(m_list));
    m_list->setAccessibleName(tr("Profils"));
    for (const auto& profile : profiles())
    {
        auto* item = new QListWidgetItem(
            APPLICATION->getThemedIcon(profile.icon), tr(profile.name), m_list);
        item->setData(Qt::AccessibleDescriptionRole, tr(profile.description));
    }
    box->addWidget(m_list, 1);

    auto* row = new QHBoxLayout;
    auto* label = new QLabel(tr("Version de Minecraft"), this);
    row->addWidget(label);
    m_version = new QComboBox(this);
    m_version->setMinimumWidth(140);
    label->setBuddy(m_version);
    row->addWidget(m_version);
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("sectionSubtitle"));
    m_status->setWordWrap(true);
    row->addWidget(m_status, 1);
    box->addLayout(row);

    m_list->setCurrentRow(0);
    connect(m_list, &QListWidget::currentRowChanged, this,
            &ProfilesPage::profileChanged);
    connect(m_version, &QComboBox::currentIndexChanged, this,
            &ProfilesPage::suggest);
}

void ProfilesPage::openedImpl()
{
    profileChanged();
}

void ProfilesPage::profileChanged()
{
    const int row = m_list->currentRow();
    if (row < 0 || m_versions.contains(row))
    {
        showVersions(m_versions.value(row));
        return;
    }
    showVersions({});
    m_status->setText(tr("Recherche des versions compatibles..."));

    const QString root = ModrinthAPI().apiRoot();
    auto* job = new NetJob("Profile::GameVersions", APPLICATION->network());
    auto replies = std::make_shared<QList<QByteArray>>();
    const auto& projects = profiles().at(row).projects;
    replies->resize(projects.size());
    for (int i = 0; i < projects.size(); ++i)
    {
        QUrl url(root + "/project/" + projects.at(i) + "/version");
        QUrlQuery query;
        query.addQueryItem("loaders", "[\"fabric\",\"iris\"]");
        query.addQueryItem("include_changelog", "false");
        url.setQuery(query);
        job->addNetAction(Net::Download::makeByteArray(url, &(*replies)[i]));
    }
    // Le tampon vit aussi longtemps que le travail qui y ecrit.
    connect(job, &NetJob::finished, job, [job, replies]() {
        job->deleteLater();
    });
    connect(job, &NetJob::failed, this, [this, row]() {
        if (row == m_list->currentRow())
        {
            m_status->setText(tr("Modrinth ne répond pas. Vérifie ta "
                                 "connexion, puis choisis à nouveau le "
                                 "profil."));
        }
    });
    connect(job, &NetJob::succeeded, this, [this, row, replies]() {
        static const QRegularExpression release("^\\d+(\\.\\d+)+$");
        QSet<QString> common;
        for (int i = 0; i < replies->size(); ++i)
        {
            QSet<QString> known;
            for (const auto& version :
                 QJsonDocument::fromJson(replies->at(i)).array())
            {
                for (const auto& game :
                     version.toObject()["game_versions"].toArray())
                {
                    known.insert(game.toString());
                }
            }
            common = i == 0 ? known : common.intersect(known);
        }
        common.removeIf([](const QString& version) {
            return !release.match(version).hasMatch();
        });
        QStringList versions = common.values();
        std::sort(versions.begin(), versions.end(),
                  [](const QString& a, const QString& b) {
                      return Version(b) < Version(a);
                  });
        m_versions.insert(row, versions);
        if (row == m_list->currentRow())
        {
            showVersions(versions);
        }
    });
    job->start();
}

void ProfilesPage::showVersions(const QStringList& versions)
{
    {
        const QSignalBlocker blocker(m_version);
        m_version->clear();
        m_version->addItems(versions);
    }
    m_version->setEnabled(!versions.isEmpty());
    m_status->setText(tr("Avec Fabric. Les mods viennent de Modrinth."));
    suggest();
}

void ProfilesPage::suggest()
{
    if (!isOpened)
    {
        return;
    }
    const int row = m_list->currentRow();
    if (row < 0 || m_version->currentIndex() < 0)
    {
        m_dialog->setSuggestedPack();
        return;
    }
    const auto& profile = profiles().at(row);
    m_dialog->setSuggestedPack(
        tr(profile.name) + ' ' + m_version->currentText(),
        new ProfileInstanceTask(profile.projects, m_version->currentText()));
}

#include "moc_ProfilesPage.cpp"
