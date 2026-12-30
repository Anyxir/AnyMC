/* AnyMC Launcher — catalogue des réglages des pages de paramètres. */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

class SettingsObject;

namespace SettingsCatalog
{
/*! Un réglage global : page propriétaire, clé INI primaire, défaut. */
struct Entry
{
    QString pageId;
    QString key;
    QVariant defaultValue;
};

/*!
 * Réglages de toutes les pages, ordre stable (puis déclaration).
 * Les défauts calés sur Application : ils se résolvent à l'appel, donc
 * après la construction d'Application (police console, chemin visualvm).
 */
const QList<Entry>& settings();

/*! Les dix identifiants des pages de paramètres globaux. */
QStringList pageIds();

/*! Réglages appartenant à une page donnée. */
QList<Entry> settingsForPage(const QString& pageId);

/*! Enregistre clé + défaut de chaque entrée dans l'objet donné. */
void registerInto(SettingsObject& settings);
}  // namespace SettingsCatalog
