/* AnyMC Launcher — boutons « Réinitialiser » par groupe (spec 5.5). */
#pragma once

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

#include <functional>

class QWidget;

namespace SettingsGroupReset
{
/*! Conteneur nommé (QGroupBox, onglet…) + clés INI qu'il porte. */
using GroupKeys = QPair<QString, QStringList>;

/*!
 * Insère un bouton « Réinitialiser » en haut à droite de chaque conteneur
 * nommé trouvé sous page. Au clic : chaque clé déclarée revient à son défaut
 * (SettingsObject::reset), puis reload() resynchronise les widgets.
 * Aucune clé renommée, aucun widget remplacé ; conteneur absent = ignoré.
 */
void attach(QWidget* page, const QList<GroupKeys>& groups,
            std::function<void()> reload);
}  // namespace SettingsGroupReset
