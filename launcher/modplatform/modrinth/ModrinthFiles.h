/* AnyMC Launcher — retrouve sur Modrinth des fichiers deja presents.
 *
 * Seule l'empreinte SHA-1 des fichiers est envoyee.
 */
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <functional>

class QObject;

namespace ModrinthFiles
{
struct Match
{
    QString sha1;
    /*! Version Modrinth telle que renvoyee par l'API, vide si inconnue. */
    QJsonObject version;
};
using Matches = QHash<QString, Match>;  // par chemin de fichier

struct Project
{
    QString id;
    QString title;
    QString description;
    QString iconUrl;
};
using Projects = QHash<QString, Project>;  // par chemin de fichier

/*! ok vaut faux si Modrinth n'a pas repondu. Rien n'est appele si context
 *  disparait avant. */
void lookup(const QStringList& files, QObject* context,
            std::function<void(bool ok, const Matches& matches)> done);

/*! Projets des fichiers connus de Modrinth, gardes en memoire. */
void identify(const QStringList& files, QObject* context,
              std::function<void(const Projects& projects)> done);
}  // namespace ModrinthFiles
