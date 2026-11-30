/* AnyMC Launcher — modele d'un paquet publie dans le depot AnyMC Packs. */
#pragma once

#include <QString>

/*!
 * Un paquet du catalogue AnyMC Packs.
 *
 * Le depot ne publie aujourd hui que des archives `mods-only` : elles
 * contiennent des fichiers de mods et ne sont pas des instances completes.
 * Le type est conserve tel quel dans le modele pour rester extensible.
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
    QString packageType;    // "mods-only" aujourd hui
    QString version;
    QString fileName;
    QString downloadUrl;
    QString sha256;
    qint64 sizeBytes = -1;

    bool isValid() const
    {
        return !id.isEmpty() && !name.isEmpty() && !minecraftVersion.isEmpty() && !loader.isEmpty()
               && !packageType.isEmpty() && !version.isEmpty() && !fileName.isEmpty() && !downloadUrl.isEmpty()
               && sizeBytes >= 0;
    }
};