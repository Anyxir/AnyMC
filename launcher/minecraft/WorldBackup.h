/* AnyMC Launcher — sauvegardes zip des mondes.
 *
 * Elles vont dans backups/, le dossier du jeu, avec ses noms : les
 * sauvegardes faites par Minecraft et par le lanceur se voient ensemble.
 */
#pragma once

#include <QFileInfoList>
#include <QString>
#include <QStringList>

#include <atomic>

namespace WorldBackup
{
enum class Kind
{
    Manual,
    /*! Seules celles-ci sont effacees quand il y en a trop. */
    Automatic
};

/*! Sauvegardes de ce monde (nom de son dossier), ou de tous si world est
 *  vide, la plus recente d'abord. */
QFileInfoList list(const QString& gameRoot, const QString& world = QString());

/*! Renvoie la raison de l'echec, vide si tout va bien. */
QString create(const QString& gameRoot, const QString& world, Kind kind,
               const std::atomic_bool& cancelled);

/*! Sauvegarde les mondes joues depuis leur derniere sauvegarde. Renvoie une
 *  ligne de journal par monde. */
QStringList createMissing(const QString& gameRoot,
                          const std::atomic_bool& cancelled);
}  // namespace WorldBackup
