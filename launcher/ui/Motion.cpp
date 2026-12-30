#include "Motion.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QHoverEvent>
#include <QLayout>
#include <QListView>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QRadialGradient>
#include <QRadioButton>
#include <QScrollBar>
#include <QTableView>
#include <QTreeView>
#include <QVariantAnimation>
#include <QWheelEvent>

#include "themes/AnyMCStyle.h"

namespace
{
constexpr int kLightInMs = 160;
constexpr int kLightOutMs = 260;
constexpr int kRippleMs = 480;
constexpr int kScrollMs = 220;
constexpr int kMenuMs = 120;
constexpr int kRowMs = 320;
constexpr int kMaxRowDelay = 300;
constexpr int kRowHoverMs = 140;
constexpr int kToggleMs = 200;
constexpr int kFrameMs = 12;

qreal progress(const QElapsedTimer& clock, int ms, int delay = 0)
{
    if (!clock.isValid())
    {
        return 1.0;
    }
    const qreal t = qreal(clock.elapsed() - delay) / ms;
    return QEasingCurve(QEasingCurve::OutCubic)
        .valueForProgress(qBound(0.0, t, 1.0));
}

/*! Reflet qui suit la souris et onde au clic, par-dessus un bouton. */
class ButtonLight : public QWidget
{
public:
    explicit ButtonLight(QAbstractButton* button) : QWidget(button)
    {
        setObjectName(QStringLiteral("buttonLight"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        m_glow.setEasingCurve(QEasingCurve::OutCubic);
        m_ripple.setEasingCurve(QEasingCurve::OutCubic);
        m_ripple.setStartValue(0.0);
        m_ripple.setEndValue(1.0);
        m_ripple.setDuration(kRippleMs);
        for (auto* animation : { &m_glow, &m_ripple })
        {
            connect(animation, &QVariantAnimation::valueChanged, this,
                    [this]() { update(); });
            connect(animation, &QVariantAnimation::finished, this,
                    [this]() { rest(); });
        }
    }

    static ButtonLight* on(QAbstractButton* button)
    {
        auto* light = static_cast<ButtonLight*>(button->findChild<QWidget*>(
            QStringLiteral("buttonLight"), Qt::FindDirectChildrenOnly));
        if (!light)
        {
            light = new ButtonLight(button);
        }
        light->setGeometry(button->rect());
        light->show();
        light->raise();
        return light;
    }

    void follow(const QPointF& pos)
    {
        m_pointer = pos;
        update();
    }

    void glow(bool on)
    {
        const qreal from = m_glow.currentValue().toReal();
        m_glow.stop();
        m_glow.setDuration(on ? kLightInMs : kLightOutMs);
        m_glow.setStartValue(from);
        m_glow.setEndValue(on ? 1.0 : 0.0);
        m_glow.start();
    }

    void ripple(const QPointF& pos)
    {
        m_origin = pos;
        m_ripple.stop();
        m_ripple.start();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(width(), height());
        const qreal radius = side <= 44 ? side / 2 : 16;
        QPainterPath shape;
        shape.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), radius,
                             radius);
        painter.setPen(Qt::NoPen);

        const qreal glow = m_glow.currentValue().toReal();
        if (glow > 0)
        {
            const qreal reach = qMax<qreal>(48, side * 1.4);
            QRadialGradient light(m_pointer, reach);
            light.setColorAt(0, QColor(255, 240, 210, int(46 * glow)));
            light.setColorAt(1, QColor(255, 240, 210, 0));
            painter.fillPath(shape, light);
        }
        if (m_ripple.state() == QAbstractAnimation::Running)
        {
            const qreal t = m_ripple.currentValue().toReal();
            const qreal far = qMax<qreal>(1, QLineF(0, 0, width(), height())
                                                     .length() * t);
            QPainterPath wave;
            wave.addEllipse(m_origin, far, far);
            painter.fillPath(shape.intersected(wave),
                             QColor(255, 245, 225, int(70 * (1 - t))));
        }
    }

private:
    void rest()
    {
        if (m_ripple.state() != QAbstractAnimation::Running &&
            m_glow.currentValue().toReal() <= 0)
        {
            hide();
        }
    }

    QPointF m_pointer;
    QPointF m_origin;
    QVariantAnimation m_glow;
    QVariantAnimation m_ripple;
};
}  // namespace

void Motion::slideFrom(QWidget* widget, const QPoint& offset, int ms)
{
    if (!AnyMCStyle::animationsEnabled())
    {
        return;
    }
    const QPoint target = widget->pos();
    widget->move(target + offset);
    auto* slide = new QPropertyAnimation(widget, "pos", widget);
    slide->setDuration(ms);
    slide->setStartValue(target + offset);
    slide->setEndValue(target);
    slide->setEasingCurve(QEasingCurve::OutQuint);
    // La fenetre a pu changer de taille entre-temps : la mise en page tranche.
    QObject::connect(slide, &QAbstractAnimation::finished, widget, [widget]() {
        auto* parent = widget->parentWidget();
        if (auto* layout = parent ? parent->layout() : nullptr)
        {
            layout->invalidate();
            layout->activate();
        }
    });
    slide->start(QAbstractAnimation::DeleteWhenStopped);
}

void Motion::fadeIn(QWidget* widget, int ms)
{
    // Un seul effet par widget : on ne remplace pas celui d un autre.
    if (!AnyMCStyle::animationsEnabled() || widget->graphicsEffect())
    {
        return;
    }
    auto* effect = new QGraphicsOpacityEffect(widget);
    effect->setOpacity(0);
    widget->setGraphicsEffect(effect);
    auto* fade = new QPropertyAnimation(effect, "opacity", effect);
    fade->setDuration(ms);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(fade, &QAbstractAnimation::finished, widget,
                     [widget]() { widget->setGraphicsEffect(nullptr); });
    fade->start();
}

bool MotionFilter::eventFilter(QObject* watched, QEvent* event)
{
    const auto type = event->type();
    if (type != QEvent::HoverEnter && type != QEvent::HoverMove &&
        type != QEvent::HoverLeave && type != QEvent::MouseButtonPress &&
        type != QEvent::Wheel && type != QEvent::Show)
    {
        return false;
    }
    if (!watched->isWidgetType() || !AnyMCStyle::animationsEnabled())
    {
        return false;
    }
    auto* widget = static_cast<QWidget*>(watched);
    if (type == QEvent::Wheel)
    {
        return smoothScroll(widget, static_cast<QWheelEvent*>(event));
    }
    if (type == QEvent::Show)
    {
        // Menus et listes deroulantes.
        if (widget->windowType() == Qt::Popup)
        {
            widget->setWindowOpacity(0);
            auto* fade =
                new QPropertyAnimation(widget, "windowOpacity", widget);
            fade->setDuration(kMenuMs);
            fade->setStartValue(0.0);
            fade->setEndValue(1.0);
            fade->start(QAbstractAnimation::DeleteWhenStopped);
        }
        return false;
    }

    auto* button = qobject_cast<QAbstractButton*>(widget);
    if (!button || !button->isEnabled() ||
        qobject_cast<QCheckBox*>(button) || qobject_cast<QRadioButton*>(button))
    {
        return false;
    }
    if (type == QEvent::MouseButtonPress)
    {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton)
        {
            ButtonLight::on(button)->ripple(mouse->position());
        }
        return false;
    }
    auto* light = ButtonLight::on(button);
    if (type == QEvent::HoverLeave)
    {
        light->glow(false);
        return false;
    }
    light->follow(static_cast<QHoverEvent*>(event)->position());
    if (type == QEvent::HoverEnter)
    {
        light->glow(true);
    }
    return false;
}

bool MotionFilter::smoothScroll(QWidget* viewport, QWheelEvent* event)
{
    auto* area = qobject_cast<QAbstractScrollArea*>(viewport->parentWidget());
    if (!area || area->viewport() != viewport)
    {
        return false;
    }
    // Pave tactile, zoom et defilement horizontal : gestes deja continus.
    const int delta = event->angleDelta().y();
    if (!event->pixelDelta().isNull() || event->modifiers() ||
        event->angleDelta().x() || qAbs(delta) < 120)
    {
        return false;
    }
    // Ces vues comptent en lignes, pas en pixels.
    const auto* items = qobject_cast<QAbstractItemView*>(area);
    const bool byItem =
        items &&
        items->verticalScrollMode() == QAbstractItemView::ScrollPerItem &&
        (qobject_cast<const QTreeView*>(items) ||
         qobject_cast<const QListView*>(items) ||
         qobject_cast<const QTableView*>(items));
    if (byItem || qobject_cast<QPlainTextEdit*>(area))
    {
        return false;
    }

    auto* bar = area->verticalScrollBar();
    auto* running = bar->findChild<QPropertyAnimation*>(
        QStringLiteral("smoothScroll"), Qt::FindDirectChildrenOnly);
    const int from = running ? running->endValue().toInt() : bar->value();
    const int step =
        qMin(bar->pageStep(),
             bar->singleStep() * QApplication::wheelScrollLines());
    const int target =
        qBound(bar->minimum(), from - step * delta / 120, bar->maximum());
    if (target == bar->value() && !running)
    {
        return false;  // En butee : le parent peut defiler.
    }
    delete running;
    auto* scroll = new QPropertyAnimation(bar, "value", bar);
    scroll->setObjectName(QStringLiteral("smoothScroll"));
    scroll->setDuration(kScrollMs);
    scroll->setStartValue(bar->value());
    scroll->setEndValue(target);
    scroll->setEasingCurve(QEasingCurve::OutCubic);
    // Attraper la barre reprend la main.
    QObject::connect(bar, &QScrollBar::sliderPressed, scroll,
                     &QAbstractAnimation::stop);
    scroll->start(QAbstractAnimation::DeleteWhenStopped);
    event->accept();
    return true;
}

ListMotion::ListMotion(QAbstractItemView* view) : QObject(view), m_view(view)
{
    setObjectName(QStringLiteral("listMotion"));
    view->viewport()->installEventFilter(this);
    // Une nouvelle liste, pas une ligne de plus.
    connect(view->model(), &QAbstractItemModel::modelReset, this,
            &ListMotion::reveal);
    connect(view->model(), &QAbstractItemModel::rowsInserted, this,
            [this](const QModelIndex&, int first) {
                if (first == 0)
                {
                    reveal();
                }
            });
    reveal();
}

ListMotion* ListMotion::of(const QStyleOptionViewItem& option)
{
    auto* view = const_cast<QAbstractItemView*>(
        qobject_cast<const QAbstractItemView*>(option.widget));
    if (!view || !AnyMCStyle::animationsEnabled())
    {
        return nullptr;
    }
    auto* motion = view->findChild<ListMotion*>(QStringLiteral("listMotion"),
                                                Qt::FindDirectChildrenOnly);
    return motion ? motion : new ListMotion(view);
}

void ListMotion::enter(QPainter* painter, const QRect& row) const
{
    // La cascade suit la place a l ecran, en liste comme en grille.
    const int delay =
        qBound(0, row.top() * 2 / 5 + row.left() / 6, kMaxRowDelay);
    const qreal shown = progress(m_revealed, kRowMs, delay);
    if (shown < 1)
    {
        painter->setOpacity(painter->opacity() * shown);
        painter->translate(0, (1 - shown) * 18);
    }
}

qreal ListMotion::hover(const QRect& row) const
{
    const QModelIndex index = m_view->indexAt(row.center());
    if (index == m_hovered)
    {
        return progress(m_hoverClock, kRowHoverMs);
    }
    if (index == m_left)
    {
        return 1 - progress(m_hoverClock, kRowHoverMs);
    }
    return 0;
}

qreal ListMotion::toggle(const QModelIndex& index, bool on)
{
    const auto known = m_switches.constFind(index);
    if (known == m_switches.constEnd())
    {
        m_switches.insert(index, on);
    }
    else if (known.value() != on)
    {
        m_switches.insert(index, on);
        m_toggled = index;
        m_toggleClock.start();
        run();
    }
    const qreal moved =
        index == m_toggled ? progress(m_toggleClock, kToggleMs) : 1.0;
    return on ? moved : 1 - moved;
}

bool ListMotion::eventFilter(QObject*, QEvent* event)
{
    switch (event->type())
    {
        case QEvent::Show:
            reveal();
            break;
        case QEvent::MouseMove:
            setHovered(
                m_view->indexAt(static_cast<QMouseEvent*>(event)->pos()));
            break;
        case QEvent::Leave:
            setHovered(QModelIndex());
            break;
        default:
            break;
    }
    return false;
}

void ListMotion::timerEvent(QTimerEvent*)
{
    m_view->viewport()->update();
    const auto running = [](const QElapsedTimer& clock, int ms) {
        return clock.isValid() && clock.elapsed() <= ms;
    };
    if (!running(m_revealed, kRowMs + kMaxRowDelay) &&
        !running(m_hoverClock, kRowHoverMs) &&
        !running(m_toggleClock, kToggleMs))
    {
        m_frames.stop();
    }
}

void ListMotion::reveal()
{
    m_switches.clear();
    m_revealed.start();
    run();
}

void ListMotion::setHovered(const QModelIndex& index)
{
    if (index == m_hovered)
    {
        return;
    }
    m_left = m_hovered;
    m_hovered = index;
    m_hoverClock.start();
    run();
}

void ListMotion::run()
{
    if (!m_frames.isActive())
    {
        m_frames.start(kFrameMs, Qt::PreciseTimer, this);
    }
}

#include "moc_Motion.cpp"
