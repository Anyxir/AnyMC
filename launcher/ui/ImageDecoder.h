/* AnyMC Launcher — images que Qt ne lit pas seul (WebP). */
#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

/*! Lit une image avec Qt puis, sous Windows, avec les codecs du systeme.
 *  Utilisable depuis n'importe quel fil. */
QImage decodeImage(const QByteArray& data);
QImage decodeImageFile(const QString& path);
