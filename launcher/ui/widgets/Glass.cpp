#include "Glass.h"

#include <QFile>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

namespace
{
/*! Relief en blocs au crépuscule, dessiné une fois par taille de fenêtre. */
QPixmap paintScene(const QSize& size, qreal ratio)
{
    QPixmap scene(size * ratio);
    scene.setDevicePixelRatio(ratio);
    const qreal w = size.width();
    const qreal h = size.height();
    const QRectF all(0, 0, w, h);
    QPainter painter(&scene);

    QLinearGradient sky(0, 0, 0, h);
    sky.setColorAt(0.0, QColor(0x15, 0x11, 0x0f));
    sky.setColorAt(0.42, QColor(0x3a, 0x2a, 0x19));
    sky.setColorAt(0.62, QColor(0x6b, 0x4a, 0x20));
    sky.setColorAt(1.0, QColor(0x12, 0x0f, 0x0d));
    painter.fillRect(all, sky);

    QRadialGradient glow(w * 0.74, h * 0.5, w * 0.42);
    glow.setColorAt(0.0, QColor(244, 199, 104, 128));
    glow.setColorAt(1.0, QColor(244, 199, 104, 0));
    painter.fillRect(all, glow);

    struct Ridge
    {
        qreal level;
        qreal height;
        int block;
        QColor color;
        qreal phase;
    };
    const Ridge ridges[] = {
        {0.56, 0.13, 28, QColor(0x4a, 0x35, 0x20), 1.1},
        {0.68, 0.12, 24, QColor(0x2f, 0x23, 0x18), 4.0},
        {0.82, 0.10, 32, QColor(0x1a, 0x15, 0x12), 2.6},
    };
    for (const auto& ridge : ridges)
    {
        for (int x = 0; x < w; x += ridge.block)
        {
            const qreal wave = qSin(x / 190.0 + ridge.phase) * 0.6 +
                               qSin(x / 71.0 + ridge.phase * 2) * 0.4;
            const int top = qRound((ridge.level + ridge.height * wave) * h /
                                   ridge.block) *
                            ridge.block;
            painter.fillRect(QRectF(x, top, ridge.block, h - top), ridge.color);
        }
    }

    QLinearGradient veil(0, 0, 0, h);
    veil.setColorAt(0.0, QColor(14, 12, 11, 41));
    veil.setColorAt(1.0, QColor(14, 12, 11, 128));
    painter.fillRect(all, veil);
    return scene;
}

QPixmap blur(const QPixmap& scene)
{
    // Réduire puis agrandir en lissant : un flou large, presque gratuit.
    const auto resized = [](const QPixmap& source, const QSize& size) {
        return source.scaled(size.expandedTo(QSize(1, 1)),
                             Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    };
    QPixmap result = resized(scene, scene.size() / 40);
    result = resized(result, scene.size() / 10);
    result = resized(result, scene.size());
    result.setDevicePixelRatio(scene.devicePixelRatio());
    return result;
}
}  // namespace

GlassBackdrop::GlassBackdrop(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    // Toutes les pages vivent sur un decor : leur style est charge ici.
    QFile style(QStringLiteral(":/themes/anymc_pages.qss"));
    if (style.open(QFile::ReadOnly | QFile::Text))
    {
        setStyleSheet(QString::fromUtf8(style.readAll()));
    }
}

void GlassBackdrop::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_scene = QPixmap();
}

void GlassBackdrop::paintEvent(QPaintEvent*)
{
    if (m_scene.isNull() ||
        !qFuzzyCompare(m_scene.devicePixelRatio(), devicePixelRatioF()))
    {
        m_scene = paintScene(size(), devicePixelRatioF());
        m_blurred = blur(m_scene);
    }
    QPainter painter(this);
    painter.drawPixmap(0, 0, m_scene);
}

GlassPanel::GlassPanel(qreal radius, QWidget* parent)
    : QWidget(parent), m_radius(radius)
{
}

QRectF GlassPanel::glassRect() const
{
    return QRectF(rect()).adjusted(kShadow + 0.5, kShadow + 0.5,
                                   -kShadow - 0.5, -kShadow - 0.5);
}

qreal GlassPanel::glassRadius() const
{
    const QRectF box = glassRect();
    return qMin(m_radius, qMin(box.width(), box.height()) / 2);
}

void GlassPanel::paintEvent(QPaintEvent*)
{
    const QRectF box = glassRect();
    if (box.width() <= 0 || box.height() <= 0)
    {
        return;
    }
    const qreal radius = glassRadius();
    QPainterPath shape;
    shape.addRoundedRect(box, radius, radius);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Ombre portée, décalée vers le bas, hors du verre seulement.
    painter.save();
    QPainterPath outside;
    outside.addRect(rect());
    painter.setClipPath(outside.subtracted(shape));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 12));
    for (int spread = kShadow - 4; spread > 0; --spread)
    {
        painter.drawRoundedRect(
            box.adjusted(-spread, 4 - spread, spread, 4 + spread),
            radius + spread, radius + spread);
    }
    painter.restore();

    // Le décor flouté, vu à travers.
    const GlassBackdrop* backdrop = nullptr;
    for (auto* parent = parentWidget(); parent && !backdrop;
         parent = parent->parentWidget())
    {
        backdrop = qobject_cast<GlassBackdrop*>(parent);
    }
    painter.save();
    painter.setClipPath(shape);
    if (backdrop && !backdrop->blurred().isNull())
    {
        painter.drawPixmap(-mapTo(backdrop, QPoint(0, 0)),
                           backdrop->blurred());
    }
    QLinearGradient body(box.topLeft(), box.bottomRight());
    body.setColorAt(0.0, QColor(255, 244, 220, 33));
    body.setColorAt(0.45, QColor(255, 240, 205, 12));
    body.setColorAt(1.0, QColor(255, 240, 205, 19));
    painter.fillPath(shape, body);
    painter.restore();

    // Liseré : la lumière vient du haut.
    QLinearGradient edge(box.topLeft(), box.bottomLeft());
    edge.setColorAt(0.0, QColor(255, 246, 225, 105));
    edge.setColorAt(qMin(0.5, 24.0 / box.height()), QColor(255, 238, 200, 43));
    edge.setColorAt(1.0, QColor(255, 235, 190, 30));
    painter.setPen(QPen(QBrush(edge), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shape);
}

#include "moc_Glass.cpp"
