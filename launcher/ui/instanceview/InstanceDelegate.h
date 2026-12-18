/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QStyledItemDelegate>

#include "InstanceView.h"  // InstanceViewMode

class ListViewDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    /*! Action cliquable sous le pointeur dans un item (spec 5.2). */
    enum class ItemAction
    {
        None, /*!< rien de cliquable */
        Play, /*!< bouton « Jouer » (carte, au survol) */
        Menu  /*!< bouton « ... » (ligne, mode liste) */
    };

    explicit ListViewDelegate(QObject* parent = 0);
    /*! Vue portant le fade de survol (spec 6 : 120 ms) ; peut être nulle,
     *  auquel cas le survol reste instantané. */
    ListViewDelegate(InstanceView* view, QObject* parent);
    virtual ~ListViewDelegate()
    {
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    void updateEditorGeometry(QWidget* editor,
                              const QStyleOptionViewItem& option,
                              const QModelIndex& index) const override;
    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;

    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;

    /*! Bascule grille/liste (branchee par InstanceView::setViewMode). */
    void setViewMode(InstanceViewMode mode)
    {
        m_mode = mode;
    }
    InstanceViewMode viewMode() const
    {
        return m_mode;
    }

    /*! Identifie l'action cliquable en `pos` (coordonnées de la vue). */
    ItemAction actionAt(const QStyleOptionViewItem& option,
                        const QModelIndex& index, const QPoint& pos) const;

private slots:
    void editingDone();

private:
    /*! Niveau de survol 0..1 (fade InstanceView si dispo, sinon MouseOver). */
    qreal hoverLevel(const QStyleOptionViewItem& opt,
                     const QModelIndex& index) const;

    void paintGridCard(QPainter* painter, const QStyleOptionViewItem& option,
                       const QModelIndex& index, QIcon::Mode mode,
                       QIcon::State state) const;
    void paintListRow(QPainter* painter, const QStyleOptionViewItem& option,
                      const QModelIndex& index, QIcon::Mode mode,
                      QIcon::State state) const;
    void paintPlayButton(QPainter* painter,
                         const QStyleOptionViewItem& option) const;

    /*! Géométrie du bouton « Jouer » (carte) / du menu « ... » (ligne). */
    QRect playRect(const QStyleOptionViewItem& option) const;
    QRect menuRect(const QStyleOptionViewItem& option) const;

    InstanceViewMode m_mode = InstanceViewMode::Grid;
    InstanceView* m_view = nullptr;
};
