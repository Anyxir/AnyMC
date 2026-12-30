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

#include "InstanceDelegate.h"
#include "ui/Motion.h"
#include <QPainter>
#include <QTextOption>
#include <QApplication>
#include <QCoreApplication>
#include <QtMath>
#include <utility>
#include <QBrush>
#include <QColor>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QList>
#include <QPalette>
#include <QPen>
#include <QPixmap>
#include <QPointF>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QStyleOption>

#include "InstanceView.h"
#include "BaseInstance.h"
#include "InstanceList.h"
#include "InstanceMeta.h"
#include <QIcon>
#include <QTextEdit>

ListViewDelegate::ListViewDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

ListViewDelegate::ListViewDelegate(InstanceView* view, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_view(view)
{
}

qreal ListViewDelegate::hoverLevel(const QStyleOptionViewItem& opt,
                                   const QModelIndex& index) const
{
    if (m_view)
    {
        // Fade anime 120 ms (spec 6) : 0..1 pour la carte survolee ou
        // en cours de sortie.
        return m_view->hoverFade(index);
    }
    return (opt.state & QStyle::State_MouseOver) ? 1.0 : 0.0;
}

namespace
{
// --- Tokens AnyMC (spec 2 et 5.2) ------------------------------------------
// Le QSS ne porte pas la geometrie des items dessines a la main : ces
// constantes sont leur unique source (aucune valeur en dur ailleurs).
constexpr int kGridCardWidth = 248;       // largeur mini, etiree par la vue
constexpr int kGridCardHeight = 88;
constexpr int kGridIconSize = 56;
constexpr int kGridPadding = 16;
constexpr int kGridGap = 14;              // icone / texte
constexpr int kListRowHeight = 56;        // ligne 56 px
constexpr int kListIconSize = 32;
constexpr int kListPadding = 12;
constexpr int kBadgeHeight = 20;
constexpr int kBadgePaddingX = 7;
constexpr int kBadgeGap = 6;
constexpr int kPlaySize = 38;             // bouton rond « Jouer »
constexpr int kMenuButtonSize = 28;
constexpr int kMenuIconSize = 16;
constexpr int kLaunchWidth = 140;         // colonne « dernier lancement »
constexpr int kStatusIconSize = 24;
constexpr int kStatusIconGap = 1;
constexpr qreal kCardRadius = 20.0;
constexpr qreal kListRadius = 10.0;       // « radius-md »
constexpr qreal kChipRadius = 6.0;        // « radius-sm »
constexpr qreal kSelectionAlpha = 0.16f;  // voile accent sur la carte
// Bordure au survol : accent a 45 % tient lieu d'accent-subtle.
constexpr qreal kHoverBorderAlpha = 0.65f;
constexpr qreal kRestFillAlpha = 0.92f;
constexpr qreal kRestBorderAlpha = 0.85f;

void drawItemBackground(QPainter* painter, const QStyleOptionViewItem& option,
                        const QRect& rect, InstanceViewMode mode, qreal hover)
{
    const bool selected = option.state & QStyle::State_Selected;
    const qreal radius =
        mode == InstanceViewMode::Grid ? kCardRadius : kListRadius;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF card = QRectF(rect).adjusted(1.0, 1.0, -1.0, -1.0);
    const QColor accent = option.palette.color(QPalette::Highlight);

    QBrush brush(Qt::NoBrush);
    QPen pen(Qt::NoPen);
    if (selected)
    {
        // Le voile accent se pose sur le fond de carte normal : la carte
        // choisie garde le meme relief que les autres.
        painter->setPen(Qt::NoPen);
        painter->setBrush(option.palette.color(QPalette::Base));
        painter->drawRoundedRect(card, radius, radius);
        QColor fill = accent;
        fill.setAlphaF(kSelectionAlpha);
        brush = fill;
        pen = QPen(accent, 1.5);
    }
    else if (hover > 0.0)
    {
        // Bordure interpolate repos (Mid) -> accent selon `hover` :
        // le survol ne clignote plus, il fond en 120 ms.
        QColor fill = option.palette.color(QPalette::Base);
        QColor restBorder = option.palette.color(QPalette::Mid);
        QColor border;
        border.setRedF(restBorder.redF() +
                       (accent.redF() - restBorder.redF()) * hover);
        border.setGreenF(restBorder.greenF() +
                         (accent.greenF() - restBorder.greenF()) * hover);
        border.setBlueF(restBorder.blueF() +
                        (accent.blueF() - restBorder.blueF()) * hover);
        border.setAlphaF(kRestBorderAlpha +
                         (kHoverBorderAlpha - kRestBorderAlpha) * hover);
        fill.setAlphaF(kRestFillAlpha);
        brush = fill;
        pen = QPen(border, 1.0 + 0.5 * hover);
    }
    else
    {
        QColor fill = option.palette.color(QPalette::Base);
        fill.setAlphaF(kRestFillAlpha);
        brush = fill;
        QColor border = option.palette.color(QPalette::Mid);
        border.setAlphaF(kRestBorderAlpha);
        pen = QPen(border, 1.0);
    }

    painter->setBrush(brush);
    painter->setPen(pen);
    painter->drawRoundedRect(card, radius, radius);
    painter->restore();
}

/*! Dessine l'icone cadre centree, sans etirement (cf. spec 3). */
void drawFittedIcon(QPainter* painter, const QStyleOptionViewItem& option,
                    const QRect& box, QIcon::Mode mode, QIcon::State state)
{
    // QIcon::paint ne grandit pas au-dela du natif : on demande un pixmap a
    // la taille voulue et on cadre sans deformation (agrandi au plus 2x).
    QSize wanted = box.size();
    const QList<QSize> available = option.icon.availableSizes(mode, state);
    if (!available.isEmpty())
    {
        // Plus grand natif disponible (l'ordre n'est pas garanti).
        QSize native = available.first();
        for (const QSize& size : available)
        {
            if (size.width() * size.height() >
                native.width() * native.height())
            {
                native = size;
            }
        }
        const qreal ratio = qreal(native.width()) / qreal(native.height());
        wanted.setHeight(int(wanted.width() / ratio));
        if (wanted.height() > box.height())
        {
            wanted.setHeight(box.height());
            wanted.setWidth(int(wanted.height() * ratio));
        }
    }
    const QPixmap raw = option.icon.pixmap(wanted, mode, state);
    QPixmap pixmap = raw;
    // QIcon::pixmap peut rendre le natif plus petit que demande : on
    // agrandit alors au plus 2x (spec grille : icone 72 px sans etirement).
    if (!pixmap.isNull() &&
        (pixmap.width() < wanted.width() || pixmap.height() < wanted.height()))
    {
        pixmap = pixmap.scaled(wanted, Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
    }
    if (!pixmap.isNull())
    {
        painter->drawPixmap(
            QPoint(box.center().x() - pixmap.width() / 2,
                   box.center().y() - pixmap.height() / 2),
            pixmap);
    }
}

/*! Pastille (badge version / loader) : fond AlternateBase, texte centre. */
void drawPill(QPainter* painter, const QStyleOptionViewItem& option,
              const QRect& rect, const QString& text, const QFont& font)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(option.palette.color(QPalette::AlternateBase));
    QColor border = option.palette.color(QPalette::Mid);
    border.setAlphaF(0.5f);
    painter->setPen(QPen(border, 1.0));
    painter->drawRoundedRect(QRectF(rect), kChipRadius, kChipRadius);
    painter->setFont(font);
    QColor textColor = option.palette.color(QPalette::Text);
    textColor.setAlphaF(0.9f);
    painter->setPen(textColor);
    painter->drawText(rect, Qt::AlignCenter, text);
    painter->restore();
}

QSize pillSize(const QFontMetrics& fm, const QString& text)
{
    return QSize(fm.horizontalAdvance(text) + kBadgePaddingX * 2, kBadgeHeight);
}

/*! Icones d'etat (en cours, echec, mise a jour) de l'instance. */
QStringList statusIconKeys(BaseInstance* instance)
{
    QStringList keys;
    if (instance->isRunning())
    {
        keys << QStringLiteral("status-running");
    }
    else if (instance->hasCrashed() || instance->hasVersionBroken())
    {
        keys << QStringLiteral("status-bad");
    }
    if (instance->hasUpdateAvailable())
    {
        keys << QStringLiteral("checkupdate");
    }
    return keys;
}

void drawStatusIcons(QPainter* painter, const QStyleOptionViewItem&,
                     const QStringList& keys, const QRect& box,
                     QIcon::Mode mode, QIcon::State state)
{
    if (keys.isEmpty())
    {
        return;
    }
    painter->save();
    painter->translate(box.topLeft());
    int x = 0;
    for (const QString& key : keys)
    {
        QIcon::fromTheme(key)
            .paint(painter, QRect(x, 0, kStatusIconSize, kStatusIconSize),
                   Qt::AlignCenter, mode, state);
        x += kStatusIconSize + kStatusIconGap;
    }
    painter->restore();
}

BaseInstance* instanceAt(const QModelIndex& index)
{
    return static_cast<BaseInstance*>(
        index.data(InstanceList::InstancePointerRole).value<void*>());
}
}  // namespace

void drawFocusRect(QPainter* painter, const QStyleOptionViewItem& option,
                   const QRect& rect)
{
    if (!(option.state & QStyle::State_HasFocus))
    {
        return;
    }
    QStyleOptionFocusRect opt;
    opt.direction = option.direction;
    opt.fontMetrics = option.fontMetrics;
    opt.palette = option.palette;
    opt.rect = rect;
    // opt.state           = option.state | QStyle::State_KeyboardFocusChange |
    // QStyle::State_Item;
    auto col = option.state & QStyle::State_Selected ? QPalette::Highlight
                                                     : QPalette::Base;
    opt.backgroundColor = option.palette.color(col);
    // Apparently some widget styles expect this hint to not be set
    painter->setRenderHint(QPainter::Antialiasing, false);

    QStyle* style =
        option.widget ? option.widget->style() : QApplication::style();

    style->drawPrimitive(QStyle::PE_FrameFocusRect, &opt, painter,
                         option.widget);

    painter->setRenderHint(QPainter::Antialiasing);
}

// TODO this can be made a lot prettier
void drawProgressOverlay(QPainter* painter, const QStyleOptionViewItem& option,
                         const int value, const int maximum)
{
    if (maximum == 0 || value == maximum)
    {
        return;
    }

    painter->save();

    qreal percent = (qreal)value / (qreal)maximum;
    QColor color = option.palette.color(QPalette::Dark);
    color.setAlphaF(0.70f);
    painter->setBrush(color);
    painter->setPen(QPen(QBrush(), 0));
    painter->drawPie(option.rect, 90 * 16, -percent * 360 * 16);

    painter->restore();
}

void ListViewDelegate::paint(QPainter* painter,
                             const QStyleOptionViewItem& option,
                             const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    painter->save();
    if (auto* motion = ListMotion::of(option))
    {
        motion->enter(painter, opt.rect);
    }
    painter->setClipRect(opt.rect, Qt::IntersectClip);

    opt.features |= QStyleOptionViewItem::WrapText;
    opt.text = index.data().toString();
    opt.textElideMode = Qt::ElideRight;

    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
    {
        mode = QIcon::Disabled;
    }
    // Pas de QIcon::Selected : Qt teinte alors l'icone de l'instance en vert,
    // la bordure et le voile accent suffisent a montrer la selection.
    QIcon::State state =
        opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;

    if (m_mode == InstanceViewMode::List)
    {
        paintListRow(painter, opt, index, mode, state);
    }
    else
    {
        paintGridCard(painter, opt, index, mode, state);
    }

    drawProgressOverlay(
        painter, opt, index.data(InstanceViewRoles::ProgressValueRole).toInt(),
        index.data(InstanceViewRoles::ProgressMaximumRole).toInt());

    painter->restore();
}

namespace
{
/*! Couleur du texte principal. */
QColor itemTextColor(const QStyleOptionViewItem& option)
{
    QPalette::ColorGroup cg = option.state & QStyle::State_Enabled
                                  ? QPalette::Normal
                                  : QPalette::Disabled;
    return option.palette.color(cg, QPalette::Text);
}
}  // namespace

void ListViewDelegate::paintGridCard(QPainter* painter,
                                     const QStyleOptionViewItem& opt,
                                     const QModelIndex& index,
                                     QIcon::Mode mode, QIcon::State state) const
{
    const QRect& rect = opt.rect;
    drawItemBackground(painter, opt, rect, InstanceViewMode::Grid,
                       hoverLevel(opt, index));

    BaseInstance* instance = instanceAt(index);

    const QRect iconBox(rect.left() + kGridPadding,
                        rect.top() + (rect.height() - kGridIconSize) / 2,
                        kGridIconSize, kGridIconSize);
    drawFittedIcon(painter, opt, iconBox, mode, state);

    const QStringList keys = instance ? statusIconKeys(instance) : QStringList();
    const int statusWidth = keys.size() * (kStatusIconSize + kStatusIconGap);
    const int textLeft = iconBox.right() + 1 + kGridGap;
    const int textWidth =
        rect.right() - kGridPadding - (statusWidth ? statusWidth + 6 : 0) -
        textLeft;

    QFont nameFont = opt.font;
    nameFont.setWeight(QFont::DemiBold);
    nameFont.setPointSizeF(opt.font.pointSizeF() * 1.12);
    const QFontMetrics nameMetrics(nameFont);
    const QFontMetrics metaMetrics(opt.font);
    int y = rect.top() + (rect.height() - nameMetrics.height() -
                          metaMetrics.height() * 2) / 2;
    const auto line = [&](const QString& text, const QFont& font,
                          const QFontMetrics& metrics, qreal alpha) {
        QColor color = itemTextColor(opt);
        color.setAlphaF(alpha);
        painter->setFont(font);
        painter->setPen(color);
        painter->drawText(QRect(textLeft, y, textWidth, metrics.height()),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          metrics.elidedText(text, Qt::ElideRight, textWidth));
        y += metrics.height();
    };
    line(opt.text, nameFont, nameMetrics, 1.0);
    if (!instance)
    {
        return;
    }
    line(QStringList{InstanceMeta::versionLabel(instance),
                     InstanceMeta::loaderDisplayName(
                         InstanceMeta::loaderLabel(instance))}
             .join(QStringLiteral(", ")),
         opt.font, metaMetrics, 0.8);
    const QString stamp = InstanceMeta::lastLaunchStamp(instance);
    line(instance->isRunning()
             ? QCoreApplication::translate("ListViewDelegate", "En cours")
         : stamp.isEmpty()
             ? QCoreApplication::translate("ListViewDelegate", "Jamais lancée")
             : stamp,
         opt.font, metaMetrics, 0.6);

    // « Jouer » au survol (fondu 120 ms), a la place des icones d'etat.
    const qreal hover = instance->isRunning() ? 0.0 : hoverLevel(opt, index);
    if (statusWidth)
    {
        painter->save();
        painter->setOpacity(painter->opacity() * (1.0 - hover));
        drawStatusIcons(painter, opt, keys,
                        QRect(rect.right() - kGridPadding - statusWidth +
                                  kStatusIconGap,
                              rect.top() + (rect.height() - kStatusIconSize) / 2,
                              statusWidth, kStatusIconSize),
                        mode, state);
        painter->restore();
    }
    if (hover > 0.0)
    {
        painter->save();
        painter->setOpacity(painter->opacity() * hover);
        paintPlayButton(painter, opt);
        painter->restore();
    }
}

void ListViewDelegate::paintPlayButton(QPainter* painter,
                                       const QStyleOptionViewItem& opt) const
{
    const QRect button = playRect(opt);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    // Un anneau de la couleur de la carte : le texte passe dessous.
    painter->setPen(QPen(opt.palette.color(QPalette::Base), 6));
    painter->setBrush(opt.palette.color(QPalette::Highlight));
    painter->drawEllipse(QRectF(button).adjusted(-3, -3, 3, 3));
    painter->restore();
    static const QIcon playIcon(
        QStringLiteral(":/icons/anymc/scalable/ui-play-on-accent.svg"));
    playIcon.paint(painter, button.adjusted(10, 10, -10, -10));
}

void ListViewDelegate::paintListRow(QPainter* painter,
                                    const QStyleOptionViewItem& opt,
                                    const QModelIndex& index,
                                    QIcon::Mode mode, QIcon::State state) const
{
    const QRect& rect = opt.rect;
    drawItemBackground(painter, opt, rect, InstanceViewMode::List,
                       hoverLevel(opt, index));

    BaseInstance* instance = instanceAt(index);
    const int centerY = rect.top() + rect.height() / 2;
    int x = rect.left() + kListPadding;

    // Icone 32 px alignee a gauche.
    const QRect iconBox(x, centerY - kListIconSize / 2, kListIconSize,
                        kListIconSize);
    drawFittedIcon(painter, opt, iconBox, mode, state);
    x += kListIconSize + kListPadding;

    const QRect menuBox = menuRect(opt);
    const QRect launchBox(menuBox.left() - 10 - kLaunchWidth, rect.top(),
                          kLaunchWidth, rect.height());

    // Nom : une seule ligne, elidee.
    const int nameWidth = qMax(120, int(rect.width() * 0.26));
    QFont nameFont = opt.font;
    nameFont.setWeight(QFont::DemiBold);
    const QFontMetrics nameMetrics(nameFont);
    painter->setFont(nameFont);
    painter->setPen(itemTextColor(opt));
    painter->drawText(
        QRect(x, rect.top(), nameWidth, rect.height()),
        Qt::AlignVCenter | Qt::AlignLeft,
        nameMetrics.elidedText(opt.text, Qt::ElideRight, nameWidth));
    x += nameWidth + kListPadding;

    // Badges version + loader, puis etats, sans jamais atteindre la date.
    if (instance)
    {
        QStringList badges;
        const QString version = InstanceMeta::versionLabel(instance);
        if (!version.isEmpty())
        {
            badges << version;
        }
        badges << InstanceMeta::loaderDisplayName(
            InstanceMeta::loaderLabel(instance));

        const QFontMetrics badgeMetrics(opt.font);
        const int badgeY = centerY - kBadgeHeight / 2;
        for (const QString& badge : std::as_const(badges))
        {
            const QSize size = pillSize(badgeMetrics, badge);
            if (x + size.width() > launchBox.left())
            {
                break;
            }
            drawPill(painter, opt, QRect(x, badgeY, size.width(),
                                         kBadgeHeight),
                     badge, opt.font);
            x += size.width() + kBadgeGap;
        }

        const QStringList keys = statusIconKeys(instance);
        if (!keys.isEmpty())
        {
            const int width = keys.size() * (kStatusIconSize + kStatusIconGap);
            if (x + width <= launchBox.left())
            {
                drawStatusIcons(
                    painter, opt, keys,
                    QRect(x, centerY - kStatusIconSize / 2, width,
                          kStatusIconSize),
                    mode, state);
            }
        }
    }

    // Dernier lancement (ou « Jamais lancee »), etouffe a droite.
    QColor muted = opt.palette.color(QPalette::Text);
    muted.setAlphaF(0.6f);
    painter->setFont(opt.font);
    painter->setPen(muted);
    const QString stamp = instance ? InstanceMeta::lastLaunchStamp(instance)
                                   : QString();
    const QString launchText =
        stamp.isEmpty()
            ? QCoreApplication::translate("ListViewDelegate", "Jamais lancée")
            : stamp;
    painter->drawText(launchBox, Qt::AlignVCenter | Qt::AlignRight,
                      opt.fontMetrics.elidedText(launchText, Qt::ElideRight,
                                                 launchBox.width()));

    // Bouton menu « ... » : toujours visible, fond au survol de la ligne
    // (fondu 120 ms spec 6).
    if (hoverLevel(opt, index) > 0.0)
    {
        painter->save();
        painter->setOpacity(painter->opacity() * hoverLevel(opt, index));
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(opt.palette.color(QPalette::AlternateBase));
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(QRectF(menuBox), kListRadius, kListRadius);
        painter->restore();
    }
    QIcon::fromTheme(QStringLiteral("ellipsis"))
        .paint(painter,
               QRect(menuBox.center().x() - kMenuIconSize / 2,
                     menuBox.center().y() - kMenuIconSize / 2, kMenuIconSize,
                     kMenuIconSize),
               Qt::AlignCenter, mode, state);
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem&,
                                 const QModelIndex&) const
{
    // Tailles fixes (spec 5.2) : la largeur utile est imposee par la vue.
    if (m_mode == InstanceViewMode::List)
    {
        return QSize(0, kListRowHeight);
    }
    return QSize(kGridCardWidth, kGridCardHeight);
}

QRect ListViewDelegate::playRect(const QStyleOptionViewItem& option) const
{
    const QRect& rect = option.rect;
    return QRect(rect.right() - kGridPadding - kPlaySize + 1,
                 rect.top() + (rect.height() - kPlaySize) / 2, kPlaySize,
                 kPlaySize);
}

QRect ListViewDelegate::menuRect(const QStyleOptionViewItem& option) const
{
    const QRect& rect = option.rect;
    return QRect(rect.right() - kListPadding - kMenuButtonSize + 1,
                 rect.top() + (rect.height() - kMenuButtonSize) / 2,
                 kMenuButtonSize, kMenuButtonSize);
}

ListViewDelegate::ItemAction ListViewDelegate::actionAt(
    const QStyleOptionViewItem& option, const QModelIndex& index,
    const QPoint& pos) const
{
    if (m_mode == InstanceViewMode::List)
    {
        return menuRect(option).contains(pos) ? ItemAction::Menu
                                              : ItemAction::None;
    }
    if (playRect(option).contains(pos))
    {
        auto instance = instanceAt(index);
        if (instance && !instance->isRunning())
        {
            return ItemAction::Play;
        }
    }
    return ItemAction::None;
}

class NoReturnTextEdit : public QTextEdit
{
    Q_OBJECT
public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease)
        {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) &&
                eventType == QEvent::KeyPress)
            {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab)
            {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            const QModelIndex& /*index*/) const
{
    QRect textRect = option.rect;
    if (m_mode == InstanceViewMode::List)
    {
        // Ligne 56 px : le champ occupe la ligne, apres l'icone.
        textRect.adjust(kListPadding + kListIconSize + kListPadding, 1,
                        -kListPadding, -1);
    }
    else
    {
        textRect.adjust(kGridPadding + kGridIconSize + kGridGap, 8, -8, -8);
    }
    editor->setGeometry(textRect);
}

void ListViewDelegate::setEditorData(QWidget* editor,
                                     const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realeditor = qobject_cast<NoReturnTextEdit*>(editor);
    realeditor->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    realeditor->append(text);
    realeditor->selectAll();
    realeditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                                    const QModelIndex& index) const
{
    QTextEdit* realeditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realeditor->toPlainText();
    text.replace(QChar('\n'), QChar(' '));
    text = text.trimmed();
    // Prevent instance names longer than 128 chars
    text.truncate(128);
    if (text.size() != 0)
    {
        model->setData(index, text);
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        const QStyleOptionViewItem& /*option*/,
                                        const QModelIndex& /*index*/) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this,
            &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"

#include "moc_InstanceDelegate.cpp"
