// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PolyMC - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "VisualGroup.h"

#include <QModelIndex>
#include <QPainter>
#include <QtMath>
#include <QApplication>
#include <QCoreApplication>
#include <QPolygonF>
#include <QDebug>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <utility>

#include "InstanceView.h"

VisualGroup::VisualGroup(const QString& text, InstanceView* view)
    : view(view), text(text), collapsed(false)
{
}

VisualGroup::VisualGroup(const VisualGroup* other)
    : view(other->view), text(other->text), collapsed(other->collapsed)
{
}

void VisualGroup::update()
{
    auto temp_items = items();
    auto itemsPerRow = view->itemsPerRow();

    int numRows = qMax(1, qCeil((qreal)temp_items.size() / (qreal)itemsPerRow));
    rows = QVector<VisualRow>(numRows);

    int maxRowHeight = 0;
    int positionInRow = 0;
    int currentRow = 0;
    int offsetFromTop = 0;
    for (auto item : std::as_const(temp_items))
    {
        if (positionInRow == itemsPerRow)
        {
            rows[currentRow].height = maxRowHeight;
            rows[currentRow].top = offsetFromTop;
            currentRow++;
            offsetFromTop += maxRowHeight + view->spacing();
            positionInRow = 0;
            maxRowHeight = 0;
        }

        QStyleOptionViewItem viewItemOption;
        view->initViewItemOption(&viewItemOption);

        auto itemHeight =
            view->itemDelegate()->sizeHint(viewItemOption, item).height();
        if (itemHeight > maxRowHeight)
        {
            maxRowHeight = itemHeight;
        }
        rows[currentRow].items.append(item);
        positionInRow++;
    }
    rows[currentRow].height = maxRowHeight;
    rows[currentRow].top = offsetFromTop;
}

QPair<int, int> VisualGroup::positionOf(const QModelIndex& index) const
{
    int y = 0;
    for (auto& row : rows)
    {
        for (auto x = 0; x < row.items.size(); x++)
        {
            if (row.items[x] == index)
            {
                return qMakePair(x, y);
            }
        }
        y++;
    }
    qWarning() << "Item" << index.row()
               << index.data(Qt::DisplayRole).toString()
               << "not found in visual group" << text;
    return qMakePair(0, 0);
}

int VisualGroup::rowTopOf(const QModelIndex& index) const
{
    auto position = positionOf(index);
    return rows[position.second].top;
}

int VisualGroup::rowHeightOf(const QModelIndex& index) const
{
    auto position = positionOf(index);
    return rows[position.second].height;
}

VisualGroup::HitResults VisualGroup::hitScan(const QPoint& pos) const
{
    VisualGroup::HitResults results = VisualGroup::NoHit;
    int y_start = verticalPosition();
    int body_start = y_start + headerHeight();
    int body_end = body_start + contentHeight() + 5;  // FIXME: wtf is this 5?
    int y = pos.y();
    // int x = pos.x();
    if (y < y_start)
    {
        results = VisualGroup::NoHit;
    }
    else if (y < body_start)
    {
        results = VisualGroup::HeaderHit;
        int collapseSize = headerHeight() - 4;

        // the icon
        QRect iconRect = QRect(view->m_leftMargin + 2, 2 + y_start,
                               collapseSize, collapseSize);
        if (iconRect.contains(pos))
        {
            results |= VisualGroup::CheckboxHit;
        }
    }
    else if (y < body_end)
    {
        results |= VisualGroup::BodyHit;
    }
    return results;
}

void VisualGroup::drawHeader(QPainter* painter,
                             const QStyleOptionViewItem& option)
{
    painter->setRenderHint(QPainter::Antialiasing);

    // En-tete de groupe : chevron, nom, nombre d'instances, filet.
    painter->save();
    QFont font(QApplication::font());
    font.setWeight(QFont::DemiBold);
    const QFontMetrics fontMetrics(font);
    const QRect box(option.rect.left(), option.rect.top(), option.rect.width(),
                    headerHeight());
    const int centerY = box.center().y();

    QColor textColor = option.palette.color(QPalette::Normal, QPalette::Text);
    QColor mutedColor = textColor;
    mutedColor.setAlphaF(0.5f);

    // Chevron, dans la zone cliquable de hitScan().
    QPen chevron(mutedColor, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter->setPen(chevron);
    painter->setBrush(Qt::NoBrush);
    const QPointF c(box.left() + 9.0, centerY + 0.5);
    if (collapsed)
    {
        painter->drawPolyline(QPolygonF(
            { c + QPointF(-2, -4), c + QPointF(2, 0), c + QPointF(-2, 4) }));
    }
    else
    {
        painter->drawPolyline(QPolygonF(
            { c + QPointF(-4, -2), c + QPointF(0, 2), c + QPointF(4, -2) }));
    }

    int count = 0;
    for (const auto& row : std::as_const(rows))
    {
        count += row.items.size();
    }
    const QString countText = QString::number(count);
    const QString title =
        text.isEmpty()
            ? QCoreApplication::translate("VisualGroup", "Sans groupe")
            : text;

    int x = box.left() + 22;
    const int available = box.right() - x -
                          fontMetrics.horizontalAdvance(countText) - 24;
    const QString shown =
        fontMetrics.elidedText(title, Qt::ElideRight, qMax(0, available));
    painter->setFont(font);
    painter->setPen(textColor);
    painter->drawText(QRect(x, box.top(), qMax(0, available), box.height()),
                      Qt::AlignLeft | Qt::AlignVCenter, shown);
    x += fontMetrics.horizontalAdvance(shown) + 8;

    painter->setPen(mutedColor);
    const int countWidth = fontMetrics.horizontalAdvance(countText);
    painter->drawText(QRect(x, box.top(), countWidth + 2, box.height()),
                      Qt::AlignLeft | Qt::AlignVCenter, countText);
    x += countWidth + 14;

    if (x < box.right())
    {
        painter->fillRect(QRect(x, centerY, box.right() - x, 1),
                          option.palette.color(QPalette::Mid));
    }
    painter->restore();
}

int VisualGroup::totalHeight() const
{
    return headerHeight() + 5 + contentHeight();  // FIXME: wtf is that '5'?
}

int VisualGroup::headerHeight() const
{
    QFont font(QApplication::font());
    font.setWeight(QFont::DemiBold);
    QFontMetrics fontMetrics(font);

    const int height = fontMetrics.height() + 1 /* 1 pixel-width gradient */
                       + 11 /* top and bottom separation */;
    return height;
    /*
    int raw = view->viewport()->fontMetrics().height() + 4;
    // add english. maybe. depends on font height.
    if (raw % 2 == 0)
        raw++;
    return std::min(raw, 25);
    */
}

int VisualGroup::contentHeight() const
{
    if (collapsed)
    {
        return 0;
    }
    auto last = rows[numRows() - 1];
    return last.top + last.height;
}

int VisualGroup::numRows() const
{
    return rows.size();
}

int VisualGroup::verticalPosition() const
{
    return m_verticalPosition;
}

QList<QModelIndex> VisualGroup::items() const
{
    QList<QModelIndex> indices;
    for (int i = 0; i < view->model()->rowCount(); ++i)
    {
        const QModelIndex index = view->model()->index(i, 0);
        if (index.data(InstanceViewRoles::GroupRole).toString() == text)
        {
            indices.append(index);
        }
    }
    return indices;
}
