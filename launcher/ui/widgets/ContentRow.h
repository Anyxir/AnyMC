/* AnyMC Launcher — ligne de contenu : icone, titre, meta, description.
 *
 * Commune a Decouvrir et au contenu d'une instance.
 */
#pragma once

#include <QPixmap>
#include <QString>
#include <QStyleOptionViewItem>

class QPainter;

struct ContentRow
{
    static constexpr int kHeight = 76;

    QString title;
    QString meta;
    QString description;
    QPixmap icon;
    bool dimmed = false;

    /*! Peint la ligne ; les commandes de droite commencent a l'abscisse
     *  right. */
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               int right) const;
};
