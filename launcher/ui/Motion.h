/* AnyMC Launcher — mouvements partages.
 *
 * MotionFilter anime toute l application (lumiere et onde des boutons,
 * defilement a la molette, menus) ; ListMotion anime les lignes d une vue
 * peintes par un delegue. Tout s arrete si Windows coupe les animations.
 */
#pragma once

#include <QBasicTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPersistentModelIndex>
#include <QStyleOptionViewItem>

class QAbstractItemView;
class QPainter;
class QWheelEvent;

namespace Motion
{
/*! Glissement d un widget depuis un decalage jusqu a sa place. */
void slideFrom(QWidget* widget, const QPoint& offset, int ms);
/*! Apparition en fondu d un widget. */
void fadeIn(QWidget* widget, int ms = 200);
}  // namespace Motion

class MotionFilter : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    /*! Defile en douceur ; faux si la vue doit gerer la molette seule. */
    bool smoothScroll(QWidget* viewport, QWheelEvent* event);
};

class ListMotion : public QObject
{
    Q_OBJECT
public:
    /*! Le mouvement de la vue d une option de delegue, ou nullptr. */
    static ListMotion* of(const QStyleOptionViewItem& option);

    /*! Place le peintre pour l entree en cascade de la ligne. */
    void enter(QPainter* painter, const QRect& row) const;
    /*! 0 au repos, 1 quand la souris est sur la ligne. */
    qreal hover(const QRect& row) const;
    /*! Position (0 a 1) d un interrupteur, animee quand il change. */
    qreal toggle(const QModelIndex& index, bool on);

    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    void timerEvent(QTimerEvent* event) override;

private:
    explicit ListMotion(QAbstractItemView* view);
    void reveal();
    void setHovered(const QModelIndex& index);
    void run();

    QAbstractItemView* m_view;
    QBasicTimer m_frames;
    QElapsedTimer m_revealed;
    QElapsedTimer m_hoverClock;
    QElapsedTimer m_toggleClock;
    QPersistentModelIndex m_hovered;
    QPersistentModelIndex m_left;
    QPersistentModelIndex m_toggled;
    QHash<QPersistentModelIndex, bool> m_switches;
};
