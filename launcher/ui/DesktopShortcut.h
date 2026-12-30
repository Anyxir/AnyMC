/* AnyMC Launcher — raccourcis du bureau vers une instance, un monde ou un
 * serveur.
 */
#pragma once

#include <QString>
#include <QStringList>

class QWidget;

/*! Cree « name » sur le bureau, puis dit si cela a marche. */
void createDesktopShortcut(QWidget* parent, const QString& name,
                           const QStringList& arguments);
