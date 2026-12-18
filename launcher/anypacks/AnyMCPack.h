/* AnyMC Launcher — modele d'un paquet publie dans le depot AnyMC Packs. */
#pragma once

#include <QString>

/*!
 * Un paquet du catalogue AnyMC Packs.
 *
 * Deux types de paquets existent :
 *  - \c mods-only : l'archive contient des fichiers de mods, installes dans
 *    le dossier de mods d'une instance Fabric compatible (creee si besoin).
 *  - \c instance : l'archive contient une instance Minecraft complete
 *    (instance.cfg, mmc-pack.json, .minecraft/ avec mods, config,
 *    resourcepacks...). Elle est importee comme une instance a part entiere.
 *
 * Aucune autre valeur de packageType n'est acceptee : le catalogue est
 * refuse au complet plutot que de deviner le traitement.
 */
class AnyMCPack
{
public:
    QString id;
    QString name;
    QString description;
    QString minecraftVersion;
    QString loader;
    QString loaderVersion;  // vide = le launcher choisit
    QString packageType;    // "mods-only" ou "instance"
    QString version;
    QString fileName;
    QString downloadUrl;
    QString sha256;
    qint64 sizeBytes = -1;
    /*! Dossier du jeu dans l'archive (".minecraft" par defaut).
     *  Seulement informatif pour les paquets de type instance. */
    QString minecraftDir = QStringLiteral(".minecraft");

    bool isValid() const
    {
        return !id.isEmpty() && !name.isEmpty() && !minecraftVersion.isEmpty() && !loader.isEmpty()
               && !packageType.isEmpty() && !version.isEmpty() && !fileName.isEmpty() && !downloadUrl.isEmpty()
               && sizeBytes >= 0;
    }

    /*! Vrai pour une instance complete, faux pour mods-only. */
    bool isFullInstance() const
    {
        return packageType.compare(QStringLiteral("instance"), Qt::CaseInsensitive) == 0;
    }
};