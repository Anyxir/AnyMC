/* AnyMC Launcher — derniers mondes et serveurs joues, toutes instances. */
#pragma once

#include <QDateTime>
#include <QImage>
#include <QList>
#include <QString>

#include <memory>

namespace nbt
{
class tag_compound;
}

struct RecentPlace
{
    QString instanceId;
    QString world;   // dossier dans saves/
    QString server;  // adresse
    QString name;
    QImage icon;
    QDateTime played;
};

struct RecentPlacesSource
{
    QString instanceId;
    QString gameRoot;
    /*! Le jeu sait s'ouvrir directement sur un monde (1.20 et plus). */
    bool worlds = false;
};

std::unique_ptr<nbt::tag_compound> parseServersDat(const QString& filename);

/*! Lit les disques : a appeler hors du fil de l'interface. */
QList<RecentPlace> findRecentPlaces(const QList<RecentPlacesSource>& sources,
                                    int count);
