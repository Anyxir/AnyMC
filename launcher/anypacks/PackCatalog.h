/* AnyMC Launcher — lecture et validation du catalogue AnyMC Packs. */
#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

#include "AnyMCPack.h"

namespace AnyMC
{
/*! Parse et valide un catalogue. Remplit `error` et retourne une liste vide
 *  au moindre probleme : mieux vaut refuser que deviner. */
QVector<AnyMCPack> parseCatalog(const QByteArray& data, QString& error);

bool isSupportedLoader(const QString& loader);

/*! Seuls "mods-only" et "instance" sont acceptes. */
bool isSupportedPackageType(const QString& packageType);

bool isSafeUrl(const QString& url);
}  // namespace AnyMC