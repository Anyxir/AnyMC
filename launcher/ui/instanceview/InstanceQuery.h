/* AnyMC Launcher — requêtes pures sur la liste des instances. */
#pragma once

#include <QList>
#include <QString>

namespace InstanceQuery
{
/*! Données d'une instance pour filtrer/trier (sans QWidget ni modèle). */
struct Entry
{
    QString id;
    QString name;
    QString group;
    QString version;
    QString loader;
    qint64 lastLaunch = -1;
    /*!< taille sur disque en octets, -1 si inconnue (spec 5.2 : tri Taille) */
    qint64 size = -1;
};

enum class SortMode
{
    Name,        /*!< ordre naturel des noms, insensible à la casse */
    LastLaunch,  /*!< lancement récent d'abord */
    Version,     /*!< ordre naturel des identifiants de version */
    Size         /*!< instance la plus lourde d'abord ; inconnues en dernier */
};

/*! Texte du réglage InstSortMode -> mode ; valeur absente/inconnue = Name. */
SortMode modeFromString(const QString& value);
/*! Mode -> texte du réglage InstSortMode (miroir de modeFromString). */
QString modeToString(SortMode mode);

/*!
 * Chargeurs réellement présents dans la liste, uniques (insensible à la
 * casse, première écriture conservée) et triés. Sert à remplir le filtre.
 */
QList<QString> availableLoaders(const QList<Entry>& entries);

/*!
 * true si `wanted` est vide (Tous) ou correspond à l'un des chargeurs
 * réels de l'instance, insensible à la casse.
 */
bool anyLoaderMatches(const QStringList& instanceLoaders, const QString& wanted);

/*! Filtre nom|groupe|id, insensible à la casse ; terme normalisé (trim). */
bool matches(const Entry& entry, const QString& searchTerm);

/*!
 * Filtre (terme + chargeurs) puis trie : groupes d'abord (ordre local),
 * puis mode à l'intérieur du groupe — miroir d'InstanceProxyModel.
 * Chargeurs vides = tous les chargeurs.
 */
QList<Entry> query(const QList<Entry>& entries, const QString& searchTerm,
                   const QList<QString>& loaders, SortMode mode);
}  // namespace InstanceQuery
