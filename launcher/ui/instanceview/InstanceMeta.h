/* AnyMC Launcher — donnees d'affichage et taille sur disque des instances.
 *
 * Logique partagee par la barre d'outils (filtre des chargeurs), le proxy
 * (tri Version/Taille) et le delegate (badges, derniere ligne). Aucun QWidget.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class BaseInstance;

namespace InstanceMeta
{
/*!
 * Chargeurs reels de l'instance : {"Fabric"}, {"Forge", "Quilt"}... Une
 * instance sans chargeur mod = {"Vanilla"}. Sert au filtre et aux badges.
 */
QStringList loaderNames(BaseInstance* instance);

/*! Etiquette jointe pour les badges : "Fabric", "Forge + Quilt", "Vanilla". */
QString loaderLabel(BaseInstance* instance);

/*! Nom affichable d'un ou plusieurs chargeurs ("fabric" -> "Fabric",
 *  "neoforge" -> "NeoForge"). Les valeurs brutes restent les cles des
 *  filtres et des API. */
QString loaderDisplayName(const QString& label);

/*! Version Minecraft ("1.21.1") ; vide si le profil est incomplet. */
QString versionLabel(BaseInstance* instance);

/*!
 * Charge les profils composants (mmc-pack.json) d'un lot d'instances en une
 * passe. A appeler une fois depuis le thread UI (demarrage, refresh), avant
 * les lectures du delegate — jamais dans paint().
 */
void warmProfiles(const QList<BaseInstance*>& instances);

/*!
 * Somme des fichiers sous `root` en octets (recursif, sans suivre les
 * liens symboliques). 0 si le dossier est absent.
 * ATTENTION : parcours disque — a appeler hors du thread UI.
 */
qint64 directorySize(const QString& root);

/*!
 * Dernier lancement formate ("03/12/2026") ; chaîne vide si jamais lancée.
 */
QString lastLaunchStamp(BaseInstance* instance);
}  // namespace InstanceMeta
