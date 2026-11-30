/* AnyMC Launcher — synchronisation des parametres Minecraft (options.txt).
 *
 * Le fichier de reference est analyse tel quel : chaque cle est conservee,
 * y compris celles propres a une version ou a un mod. A la fermeture du jeu,
 * les parametres sont sauvegardes avec horodatage puis fusionnes dans le
 * fichier de reference. L'historique est restaurable.
 */
#pragma once

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>

namespace AnyMC
{
/*! Un parametre lu dans un fichier options.txt. */
struct OptionEntry
{
    QString key;
    QString value;
};

/*! Lit un fichier options.txt. L'ordre et les doublons sont conserves. */
QVector<OptionEntry> readOptions(const QString& path, bool& ok, int& version);

/*! Ecrit un fichier options.txt atomiquement (QSaveFile). */
bool writeOptions(const QString& path, const QVector<OptionEntry>& entries, int version);

/*! Clefs presentes dans les deux jeux, valeurs differentes. */
QStringList conflictingKeys(const QVector<OptionEntry>& current, const QVector<OptionEntry>& reference);

/*! Fusionne : les clefs du reference sont ajoutees si absentes. */
QVector<OptionEntry> mergeOptions(const QVector<OptionEntry>& current, const QVector<OptionEntry>& reference);

/*! Chemin d'une sauvegarde horodotee dans le dossier d'historique. */
QString historyEntryPath(const QString& historyDir, const QDateTime& when);
}  // namespace AnyMC