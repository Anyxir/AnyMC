#include "PackIndex.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "Application.h"
#include "FileSystem.h"
#include "anypacks/PackCatalog.h"
#include "net/Download.h"
#include "net/NetJob.h"

namespace
{
/*! Catalogue officiel AnyMC Packs (branche main du depot). */
const QString kCatalogUrl = "https://raw.githubusercontent.com/Anyxir/AnyMC-Packs/main/catalog.json";
}  // namespace

PackIndex::PackIndex(QObject* parent) : QObject(parent)
{
}

QString PackIndex::cacheFilePath()
{
    return FS::PathCombine(APPLICATION->root(), "anymc-packs", "catalog.json");
}

void PackIndex::reload()
{
    if (m_loading)
    {
        return;
    }
    m_loading = true;
    qDebug() << "AnyMC: recuperation du catalogue" << kCatalogUrl;

    // Le sink appartient a la connexion : il vit jusqu'a la fin du travail.
    auto* data = new QByteArray();
    auto* job = new NetJob("AnyMC pack catalog", APPLICATION->network());
    job->addNetAction(Net::Download::makeByteArray(kCatalogUrl, data));

    connect(job, &NetJob::succeeded, this, [this, data, job]() {
        job->deleteLater();
        m_loading = false;

        const QByteArray payload = *data;
        delete data;

        saveToCache(payload);

        QString error;
        const auto packs = AnyMC::parseCatalog(payload, error);
        if (!error.isEmpty())
        {
            emit failed(error);
            return;
        }
        emit packsReady(packs);
    });

    connect(job, &NetJob::failed, this, [this, data, job](const QString& reason) {
        job->deleteLater();
        delete data;
        m_loading = false;
        qDebug() << "AnyMC: catalogue inaccessible (" << reason << "), essai du cache local.";
        loadFromCache();
    });

    job->start();
}

void PackIndex::loadFromCache()
{
    QFile file(cacheFilePath());
    if (!file.open(QFile::ReadOnly))
    {
        emit failed(tr("Catalogue AnyMC indisponible et aucun cache local."));
        return;
    }
    const QByteArray data = file.readAll();
    file.close();

    QString error;
    const auto packs = AnyMC::parseCatalog(data, error);
    if (!error.isEmpty())
    {
        emit failed(error);
        return;
    }
    emit packsReady(packs);
}

void PackIndex::saveToCache(const QByteArray& data)
{
    const QString path = cacheFilePath();
    FS::ensureFolderPathExists(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QFile::WriteOnly))
    {
        file.write(data);
        file.close();
    }
}

#include "moc_PackIndex.cpp"