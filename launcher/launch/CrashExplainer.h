/* AnyMC Launcher — dit en clair pourquoi le jeu s'est arrete. */
#pragma once

#include <QString>

/*! Cause et remede, d'apres le journal et le rapport de crash. Vide si rien
 *  de connu n'y figure. */
QString explainCrash(const QString& log);
