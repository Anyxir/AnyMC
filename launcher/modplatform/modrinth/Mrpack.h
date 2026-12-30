/* AnyMC Launcher — ecriture d'un modpack Modrinth (.mrpack).
 *
 * https://support.modrinth.com/en/articles/8802351-modrinth-modpack-format
 */
#pragma once

#include <QFileInfoList>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

namespace Mrpack
{
/*! Entree de files : le fichier d'une version Modrinth, range dans folder.
 *  sha1 choisit le fichier ; vide, c'est le principal. Objet vide si
 *  introuvable. */
QJsonObject fileEntry(const QJsonObject& version, const QString& folder,
                      const QString& sha1 = QString(), bool optional = false);

/*! overrides : fichiers de root recopies tels quels dans le modpack. */
bool write(const QString& target, const QString& name,
           const QJsonObject& dependencies, const QJsonArray& files,
           const QString& root = QString(),
           const QFileInfoList& overrides = {});
}  // namespace Mrpack
