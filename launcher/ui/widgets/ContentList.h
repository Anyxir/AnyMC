/* AnyMC Launcher — habillage commun des listes d'une instance : en-tete a
 * boutons, lignes a icone, etat vide.
 */
#pragma once

#include <QStyledItemDelegate>
#include <QWidget>

#include <functional>

#include "ContentRow.h"

class EmptyState;
class QAction;
class QHBoxLayout;
class QPushButton;
class QTreeView;

/*! Une seule colonne visible, sans en-tete ni grille : le delegue peint
 *  tout. */
void setupContentList(QTreeView* view, int column);

/*! Montre state a la place de view tant que son modele est vide. */
void showWhenEmpty(QTreeView* view, EmptyState* state);

/*! Boutons d'une page, suivis du menu « Plus d'actions ». */
class PageHeader : public QWidget
{
    Q_OBJECT

public:
    explicit PageHeader(QWidget* parent = nullptr);

    QPushButton* addButton(QAction* action, const QString& icon,
                           bool primary = false);

signals:
    void menuRequested(const QPoint& global);

private:
    QHBoxLayout* m_layout;
};

/*! Ligne avec un bouton Jouer ; un double-clic joue aussi. */
class PlayRowDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using RowOf = std::function<ContentRow(const QModelIndex&)>;

    PlayRowDelegate(RowOf rowOf, QTreeView* view);

    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;

signals:
    void played(const QModelIndex& index);

private:
    RowOf m_rowOf;
};
