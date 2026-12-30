/* AnyMC Launcher — garde un pack actif quand son fichier change de nom. */
#pragma once

#include <QString>

/*! Remplace le nom du pack dans les reglages du jeu et des shaders, et
 *  reprend les options de l'ancien shader. */
void renamePackReferences(const QString& gameRoot, const QString& oldName,
                          const QString& newName);
