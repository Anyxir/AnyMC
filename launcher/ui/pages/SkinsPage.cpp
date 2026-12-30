#include "SkinsPage.h"

#include <QBoxLayout>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHttpMultiPart>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QRegularExpression>

#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"
#include "ui/pages/modplatform/LogoCache.h"
#include "ui/themes/AnyMCStyle.h"

namespace
{
QNetworkRequest request(const QString& url)
{
    QNetworkRequest request{ QUrl(url) };
    request.setHeader(QNetworkRequest::UserAgentHeader, BuildConfig.USER_AGENT);
    request.setTransferTimeout(60000);
    return request;
}

QPixmap enlarge(const QImage& front, const QSize& size, qreal ratio)
{
    // Les pixels d'un skin restent nets.
    QPixmap pixmap = QPixmap::fromImage(front.scaled(
        size * ratio, Qt::KeepAspectRatio, Qt::FastTransformation));
    pixmap.setDevicePixelRatio(ratio);
    return pixmap;
}
}  // namespace

QString SkinsPage::library()
{
    return QDir("skins").absolutePath();
}

SkinsPage::SkinsPage(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("skinsPage"));
    m_textures = new LogoCache("images", "Skin Download", "utilisateur",
                               LogoCache::Skip::EmptyUrl, this);
    connect(m_textures, &LogoCache::logoLoaded, this,
            &SkinsPage::updateIcons);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 8, 28, 24);
    root->setSpacing(16);

    auto* header = new QHBoxLayout;
    header->setSpacing(8);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto* title = new QLabel(tr("Skins"), this);
    title->setObjectName(QStringLiteral("sectionTitle"));
    titles->addWidget(title);
    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName(QStringLiteral("sectionSubtitle"));
    m_subtitle->setWordWrap(true);
    titles->addWidget(m_subtitle);
    header->addLayout(titles, 1);
    m_fromPlayer = new QPushButton(APPLICATION->getThemedIcon("utilisateur"),
                                   tr("Skin d'un joueur"), this);
    connect(m_fromPlayer, &QPushButton::clicked, this,
            &SkinsPage::addFromPlayer);
    header->addWidget(m_fromPlayer);
    m_fromFile = new QPushButton(APPLICATION->getThemedIcon("plus"),
                                 tr("Importer un PNG"), this);
    connect(m_fromFile, &QPushButton::clicked, this, &SkinsPage::addFromFile);
    header->addWidget(m_fromFile);
    root->addLayout(header);

    auto* body = new QHBoxLayout;
    body->setSpacing(16);
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("contentSurface"));
    card->setFixedWidth(300);
    auto* cardBox = new QVBoxLayout(card);
    cardBox->setContentsMargins(20, 24, 20, 24);
    cardBox->setSpacing(12);
    cardBox->addStretch(1);
    m_preview = new QLabel(card);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setMinimumHeight(352);
    cardBox->addWidget(m_preview);
    m_name = new QLabel(card);
    m_name->setAlignment(Qt::AlignCenter);
    AnyMCStyle::makeCardTitle(m_name);
    cardBox->addWidget(m_name);
    m_apply = new QPushButton(tr("Utiliser ce skin"), card);
    AnyMCStyle::setButtonVariant(m_apply, AnyMCStyle::ButtonVariant::Primary);
    connect(m_apply, &QPushButton::clicked, this, &SkinsPage::apply);
    cardBox->addWidget(m_apply, 0, Qt::AlignHCenter);
    m_status = new QLabel(card);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);
    AnyMCStyle::makeMutedText(m_status);
    cardBox->addWidget(m_status);
    cardBox->addStretch(1);
    body->addWidget(card);

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("skinList"));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setViewMode(QListView::IconMode);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setMovement(QListView::Static);
    m_list->setIconSize(QSize(64, 128));
    m_list->setGridSize(QSize(162, 200));
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setAccessibleName(tr("Skins enregistrés"));
    connect(m_list, &QListWidget::currentRowChanged, this,
            &SkinsPage::updatePreview);
    connect(m_list, &QListWidget::itemActivated, this, &SkinsPage::apply);
    body->addWidget(m_list, 1);
    root->addLayout(body, 1);
}

void SkinsPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    reload();
}

QList<MinecraftInstance*> SkinsPage::targets() const
{
    QList<MinecraftInstance*> found;
    const auto instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i)
    {
        auto* instance =
            dynamic_cast<MinecraftInstance*>(instances->at(i).get());
        if (instance && SkinsRestorer::isInstalled(instance->modsRoot()))
        {
            found.append(instance);
        }
    }
    return found;
}

void SkinsPage::reload()
{
    m_account = APPLICATION->accounts()->defaultAccount();
    m_subtitle->setText(
        !m_account ? tr("Ajoute d'abord un compte, avec le bouton en bas à "
                        "gauche.")
        : m_account->isOffline()
            ? tr("Compte hors ligne %1. Ton skin est appliqué en jeu par le "
                 "mod SkinsRestorer.")
                  .arg(m_account->profileName())
            : tr("Compte %1. Le mod SkinsRestorer remplace ton skin dans tes "
                 "mondes.")
                  .arg(m_account->profileName()));

    const QString uuid = m_account ? m_account->profileId() : QString();
    m_skins = SkinsRestorer::readSkins(library());
    m_current = SkinsRestorer::currentSkin(library(), uuid);
    for (auto* instance : targets())
    {
        const QString folder = SkinsRestorer::folderIn(instance->gameRoot());
        for (const auto& skin : SkinsRestorer::readSkins(folder))
        {
            if (!m_skins.contains(skin))
            {
                m_skins.append(skin);
            }
        }
        // Rien choisi depuis le lanceur : le choix fait en jeu compte.
        if (!m_current.isValid())
        {
            m_current = SkinsRestorer::currentSkin(folder, uuid);
        }
    }
    const int current = m_skins.indexOf(m_current);
    if (current > 0)
    {
        m_skins.move(current, 0);
    }

    m_list->clear();
    for (const auto& skin : std::as_const(m_skins))
    {
        auto* item = new QListWidgetItem(
            skin == m_current ? tr("%1 (actuel)").arg(skin.label())
                              : skin.label(),
            m_list);
        item->setTextAlignment(Qt::AlignHCenter | Qt::AlignBottom);
        item->setSizeHint(QSize(150, 188));
    }
    updateIcons();
    m_list->setCurrentRow(m_skins.isEmpty() ? -1 : 0);
    updatePreview();
}

void SkinsPage::updateIcons()
{
    for (int row = 0; row < m_skins.size(); ++row)
    {
        const auto& skin = m_skins.at(row);
        const QString url = skin.textureUrl();
        const QString path = m_textures->path(url.section('/', -1), url);
        const QImage front =
            SkinsRestorer::renderFront(QImage(path), skin.isSlim());
        if (!front.isNull())
        {
            m_list->item(row)->setIcon(
                enlarge(front, QSize(64, 128), devicePixelRatioF()));
            m_list->item(row)->setData(Qt::UserRole, front);
        }
    }
    updatePreview();
}

void SkinsPage::updatePreview()
{
    const auto* item = m_list->currentItem();
    const QImage front =
        item ? item->data(Qt::UserRole).value<QImage>() : QImage();
    m_preview->setPixmap(
        front.isNull() ? QPixmap()
                       : enlarge(front, QSize(176, 352), devicePixelRatioF()));
    m_name->setText(item ? item->text() : tr("Aucun skin"));
    const int count = int(targets().size());
    m_apply->setEnabled(item && m_account && count > 0);
    m_status->setText(
        count == 0 ? tr("Aucune instance n'a le mod SkinsRestorer. Ajoute-le "
                        "depuis Découvrir, onglet Essentiels.")
        : count == 1 ? tr("Appliqué dans 1 instance, à la prochaine partie.")
                     : tr("Appliqué dans %1 instances, à la prochaine partie.")
                           .arg(count));
}

void SkinsPage::apply()
{
    const int row = m_list->currentRow();
    if (row < 0 || !m_apply->isEnabled())
    {
        return;
    }
    const auto skin = m_skins.at(row);
    const QString uuid = m_account->profileId();
    QStringList refused;
    // Le lanceur garde le choix pour les instances ajoutees plus tard.
    if (!SkinsRestorer::applySkin(library(), uuid, skin))
    {
        refused << library();
    }
    for (auto* instance : targets())
    {
        if (!SkinsRestorer::applySkin(
                SkinsRestorer::folderIn(instance->gameRoot()), uuid, skin))
        {
            refused << instance->name();
        }
    }
    if (refused.isEmpty())
    {
        emit applied(tr("%1 sera ton skin à la prochaine partie.")
                         .arg(skin.label()));
    }
    else
    {
        emit failed(tr("Skin non enregistré dans : %1")
                        .arg(refused.join(QStringLiteral(", "))));
    }
    reload();
}

void SkinsPage::add(const SkinsRestorer::Skin& skin)
{
    if (skin.textureUrl().isEmpty() ||
        skin.data["signature"].toString().isEmpty() ||
        !SkinsRestorer::saveSkin(library(), skin))
    {
        emit failed(tr("Ce skin n'a pas pu être enregistré."));
        return;
    }
    reload();
    m_list->setCurrentRow(int(m_skins.indexOf(skin)));
}

void SkinsPage::readReply(QNetworkReply* reply, const QString& notFound,
                          std::function<void(const QJsonObject&)> done)
{
    m_fromPlayer->setEnabled(false);
    m_fromFile->setEnabled(false);
    connect(reply, &QNetworkReply::finished, this, [=]() {
        reply->deleteLater();
        m_fromPlayer->setEnabled(true);
        m_fromFile->setEnabled(true);
        const auto body = QJsonDocument::fromJson(reply->readAll()).object();
        const int status =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError && !body.isEmpty())
        {
            done(body);
        }
        else if (status == 429)
        {
            emit failed(tr("Trop de demandes d'un coup. Réessaie dans une "
                           "minute."));
        }
        else if (status == 0)
        {
            emit failed(tr("Pas de réponse du serveur. Vérifie ta connexion."));
        }
        else
        {
            emit failed(notFound);
        }
    });
}

void SkinsPage::addFromPlayer()
{
    bool ok = false;
    const QString name =
        QInputDialog::getText(this, tr("Skin d'un joueur"),
                              tr("Pseudo d'un compte Minecraft officiel"),
                              QLineEdit::Normal, QString(), &ok)
            .trimmed();
    if (!ok || name.isEmpty())
    {
        return;
    }
    static const QRegularExpression valid("^[A-Za-z0-9_]{1,25}$");
    if (!valid.match(name).hasMatch())
    {
        emit failed(tr("Un pseudo ne contient que des lettres, des chiffres et "
                       "des tirets bas."));
        return;
    }
    const QString missing = tr("Aucun compte Minecraft ne s'appelle %1.")
                                .arg(name);
    auto network = APPLICATION->network();
    readReply(
        network->get(request("https://api.minecraftservices.com/minecraft/"
                             "profile/lookup/name/" +
                             name)),
        missing, [=](const QJsonObject& profile) {
            readReply(
                network->get(request("https://sessionserver.mojang.com/session/"
                                     "minecraft/profile/" +
                                     profile["id"].toString() +
                                     "?unsigned=false")),
                missing, [=](const QJsonObject& session) {
                    const auto textures =
                        session["properties"].toArray().first().toObject();
                    add(SkinsRestorer::customSkin(
                        SkinsRestorer::identifierFor(name),
                        textures["value"].toString(),
                        textures["signature"].toString()));
                });
        });
}

void SkinsPage::addFromFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importer un skin"), QString(), tr("Skin Minecraft (*.png)"));
    if (path.isEmpty())
    {
        return;
    }
    const QImage image(path);
    if (SkinsRestorer::renderFront(image, false).isNull())
    {
        emit failed(tr("Un skin est une image PNG de 64 x 64 ou 64 x 32 "
                       "pixels."));
        return;
    }
    // Le jeu n'accepte que des skins signes par Mojang : MineSkin s'en charge.
    const auto answer = QMessageBox::question(
        this, tr("Envoyer ce skin à MineSkin ?"),
        tr("Minecraft n'affiche que des skins signés. Le site mineskin.org va "
           "recevoir cette image, la mettre en ligne et la signer. Elle ne "
           "sera pas listée sur le site, mais toute personne qui a son "
           "adresse pourra la voir."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
    {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        emit failed(tr("Ce fichier ne peut pas être lu."));
        return;
    }
    auto* form = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    QHttpPart picture;
    picture.setHeader(QNetworkRequest::ContentTypeHeader, "image/png");
    picture.setHeader(QNetworkRequest::ContentDispositionHeader,
                      "form-data; name=\"file\"; filename=\"skin.png\"");
    picture.setBody(file.readAll());
    form->append(picture);
    QHttpPart visibility;
    visibility.setHeader(QNetworkRequest::ContentDispositionHeader,
                         "form-data; name=\"visibility\"");
    visibility.setBody("unlisted");
    form->append(visibility);
    auto* reply = APPLICATION->network()->post(
        request("https://api.mineskin.org/v2/generate"), form);
    form->setParent(reply);

    QString identifier =
        SkinsRestorer::identifierFor(QFileInfo(path).completeBaseName());
    const QString base = identifier;
    for (int i = 2;
         QFile::exists(FS::PathCombine(library(), "skins",
                                       identifier + ".customskin"));
         ++i)
    {
        identifier = base + '-' + QString::number(i);
    }
    readReply(reply, tr("MineSkin a refusé cette image."),
              [=](const QJsonObject& body) {
                  const auto data = body["skin"]
                                        .toObject()["texture"]
                                        .toObject()["data"]
                                        .toObject();
                  add(SkinsRestorer::customSkin(identifier,
                                                data["value"].toString(),
                                                data["signature"].toString()));
              });
}

#include "moc_SkinsPage.cpp"
