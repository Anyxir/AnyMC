#include "ContentList.h"

#include <QAction>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>
#include <QTreeView>

#include "Application.h"
#include "ui/Motion.h"
#include "ui/themes/AnyMCStyle.h"
#include "ui/widgets/EmptyState.h"

namespace
{
const QColor kInk(0x1c, 0x15, 0x07);

QRect playRect(const QRect& row)
{
    return QRect(row.right() - 14 - 92, row.center().y() - 16, 92, 32);
}
}  // namespace

void setupContentList(QTreeView* view, int column)
{
    view->setObjectName(QStringLiteral("contentList"));
    view->setHeaderHidden(true);
    view->setAlternatingRowColors(false);
    view->setUniformRowHeights(true);
    view->setMouseTracking(true);
    view->setIndentation(0);
    view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (int i = 0; i < view->model()->columnCount(); ++i)
    {
        view->setColumnHidden(i, i != column);
    }
}

void showWhenEmpty(QTreeView* view, EmptyState* state)
{
    const auto update = [view, state]() {
        const bool empty = view->model()->rowCount() == 0;
        view->setVisible(!empty);
        state->setVisible(empty);
    };
    auto* model = view->model();
    QObject::connect(model, &QAbstractItemModel::modelReset, state, update);
    QObject::connect(model, &QAbstractItemModel::rowsInserted, state, update);
    QObject::connect(model, &QAbstractItemModel::rowsRemoved, state, update);
    update();
}

PageHeader::PageHeader(QWidget* parent)
    : QWidget(parent), m_layout(new QHBoxLayout(this))
{
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(8);
    auto* more = new QToolButton(this);
    more->setObjectName(QStringLiteral("pageMore"));
    more->setIcon(APPLICATION->getThemedIcon("ellipsis"));
    more->setIconSize(QSize(18, 18));
    more->setToolTip(tr("Plus d'actions"));
    more->setAccessibleName(tr("Plus d'actions"));
    m_layout->addWidget(more);
    connect(more, &QToolButton::clicked, this, [this, more]() {
        emit menuRequested(more->mapToGlobal(QPoint(0, more->height() + 4)));
    });
}

QPushButton* PageHeader::addButton(QAction* action, const QString& icon,
                                   bool primary)
{
    QPixmap pixmap = APPLICATION->getThemedIcon(icon).pixmap(
        QSize(18, 18), devicePixelRatioF());
    if (primary)
    {
        // Encre sombre sur l'or.
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(pixmap.rect(), kInk);
    }
    auto* button = new QPushButton(QIcon(pixmap), action->text(), this);
    if (primary)
    {
        AnyMCStyle::setButtonVariant(button,
                                     AnyMCStyle::ButtonVariant::Primary);
    }
    button->setToolTip(action->toolTip());
    button->setEnabled(action->isEnabled());
    connect(button, &QPushButton::clicked, action, &QAction::trigger);
    connect(action, &QAction::enabledChanged, button, &QWidget::setEnabled);
    // Le menu reste au bout.
    m_layout->insertWidget(m_layout->count() - 1, button);
    return button;
}

PlayRowDelegate::PlayRowDelegate(RowOf rowOf, QTreeView* view)
    : QStyledItemDelegate(view), m_rowOf(std::move(rowOf))
{
    connect(view, &QTreeView::doubleClicked, this, &PlayRowDelegate::played);
}

QSize PlayRowDelegate::sizeHint(const QStyleOptionViewItem&,
                                const QModelIndex&) const
{
    return QSize(200, ContentRow::kHeight);
}

void PlayRowDelegate::paint(QPainter* painter,
                            const QStyleOptionViewItem& option,
                            const QModelIndex& index) const
{
    const QRect button = playRect(option.rect);
    painter->save();
    if (auto* motion = ListMotion::of(option))
    {
        motion->enter(painter, option.rect);
    }
    m_rowOf(index).paint(painter, option, button.left());

    const auto* view = qobject_cast<const QAbstractItemView*>(option.widget);
    const bool hovered =
        view && (option.state & QStyle::State_MouseOver) &&
        button.contains(view->viewport()->mapFromGlobal(QCursor::pos()));
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(hovered ? QColor(0xf0, 0xd5, 0x8e)
                              : QColor(0xdc, 0xb7, 0x5f));
    painter->drawRoundedRect(button, 16, 16);
    QFont font = option.font;
    font.setPointSizeF(10);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(kInk);
    painter->drawText(button, Qt::AlignCenter, tr("Jouer"));
    painter->restore();
    painter->restore();
}

bool PlayRowDelegate::editorEvent(QEvent* event, QAbstractItemModel*,
                                  const QStyleOptionViewItem& option,
                                  const QModelIndex& index)
{
    if (event->type() == QEvent::MouseMove)
    {
        if (auto* view = qobject_cast<const QAbstractItemView*>(option.widget))
        {
            view->viewport()->update();
        }
        return false;
    }
    if (event->type() != QEvent::MouseButtonRelease)
    {
        return false;
    }
    const auto* mouse = static_cast<QMouseEvent*>(event);
    if (mouse->button() != Qt::LeftButton ||
        !playRect(option.rect).contains(mouse->pos()))
    {
        return false;
    }
    emit played(index);
    return true;
}
