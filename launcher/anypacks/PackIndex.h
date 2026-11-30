/* AnyMC Launcher — acces au catalogue AnyMC Packs.
 *
 * Recupere le catalogue publie, le valide et le met en cache localement pour
 * que la page Decouvrir reste consultable hors ligne.
 */
#pragma once

#include <QObject>
#include <QString>
#include <QVector>

#include "anypacks/AnyMCPack.h"

class NetJob;

class PackIndex : public QObject
{
    Q_OBJECT
public:
    explicit PackIndex(QObject* parent = nullptr);

    /*! Declenche la recuperation (reseau, puis cache en cas d'echec). */
    void reload();

    /*! Emplaceusement du cache local. */
    static QString cacheFilePath();

signals:
    void packsReady(const QVector<AnyMCPack>& packs);
    void failed(const QString& reason);

private:
    void loadFromCache();
    void saveToCache(const QByteArray& data);

    bool m_loading = false;
};