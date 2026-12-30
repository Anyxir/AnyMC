#include "ContentRow.h"

#include <QPainter>
#include <QPainterPath>

#include "ui/Motion.h"

void ContentRow::paint(QPainter* painter, const QStyleOptionViewItem& option,
                       int right) const
{
    const auto* motion = ListMotion::of(option);
    const qreal hover =
        motion ? motion->hover(option.rect)
               : (option.state & QStyle::State_MouseOver ? 1.0 : 0.0);
    const bool selected = option.state & QStyle::State_Selected;
    const bool focused = selected && (option.state & QStyle::State_Active);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing |
                            QPainter::SmoothPixmapTransform);
    const QRectF row = QRectF(option.rect).adjusted(2.5, 2.5, -2.5, -2.5);
    if (hover > 0 || selected)
    {
        painter->setPen(focused ? QPen(QColor(0xdc, 0xb7, 0x5f, 150))
                                : QPen(Qt::NoPen));
        painter->setBrush(QColor(255, 240, 210,
                                 int(selected ? 8 + 6 * hover : 14 * hover)));
        painter->drawRoundedRect(row, 14, 14);
    }

    const QRect box(option.rect.left() + 14, option.rect.center().y() - 24, 48,
                    48);
    QPainterPath mask;
    mask.addRoundedRect(box, 12, 12);
    painter->save();
    // L image avance un peu sous la souris.
    painter->translate(QRectF(box).center());
    painter->scale(1 + 0.06 * hover, 1 + 0.06 * hover);
    painter->translate(-QRectF(box).center());
    painter->setClipPath(mask);
    painter->fillRect(box, QColor(255, 240, 210, 18));
    if (dimmed)
    {
        painter->setOpacity(0.4);
    }
    if (icon.isNull())
    {
        QFont initial = option.font;
        initial.setPointSizeF(16);
        initial.setWeight(QFont::DemiBold);
        painter->setFont(initial);
        painter->setPen(QColor(0xf0, 0xd5, 0x8e));
        painter->drawText(box, Qt::AlignCenter, title.left(1).toUpper());
    }
    else
    {
        QRect target(QPoint(), icon.size().scaled(box.size(),
                                                  Qt::KeepAspectRatio));
        target.moveCenter(box.center());
        painter->drawPixmap(target, icon);
    }
    painter->restore();

    const int left = box.right() + 16;
    const int width = qMax(0, right - 16 - left);
    QFont titleFont = option.font;
    titleFont.setPointSizeF(11.5);
    titleFont.setWeight(QFont::DemiBold);
    QFont body = option.font;
    body.setPointSizeF(10);
    const QFontMetrics titleMetrics(titleFont);
    const QFontMetrics bodyMetrics(body);
    const int textHeight =
        titleMetrics.height() +
        (description.isEmpty() ? 0 : bodyMetrics.height() + 4);
    const int top = option.rect.center().y() - textHeight / 2;

    painter->setFont(titleFont);
    painter->setPen(dimmed ? QColor(0xa1, 0x97, 0x8a)
                           : QColor(0xf6, 0xf1, 0xe7));
    const QString name =
        titleMetrics.elidedText(title, Qt::ElideRight, width);
    painter->drawText(QRect(left, top, width, titleMetrics.height()),
                      Qt::AlignVCenter, name);

    // La meta cede la place aux longs noms.
    painter->setFont(body);
    painter->setPen(QColor(0xa1, 0x97, 0x8a));
    const int after = titleMetrics.horizontalAdvance(name) + 10;
    const int rest = qMax(0, width - after);
    painter->drawText(QRect(left + after, top + 1, rest, titleMetrics.height()),
                      Qt::AlignVCenter,
                      bodyMetrics.elidedText(meta, Qt::ElideRight, rest));

    painter->setPen(dimmed ? QColor(0xa1, 0x97, 0x8a)
                           : QColor(0xc9, 0xc0, 0xb0));
    painter->drawText(QRect(left, top + titleMetrics.height() + 4, width,
                            bodyMetrics.height()),
                      Qt::AlignVCenter,
                      bodyMetrics.elidedText(description.simplified(),
                                             Qt::ElideRight, width));
    painter->restore();
}
