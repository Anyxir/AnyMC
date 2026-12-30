#include "GlassTabs.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>

#include "ui/themes/AnyMCStyle.h"

GlassTabs::GlassTabs(const QStringList& labels, QWidget* parent)
    : GlassPanel(999, parent), m_group(new QButtonGroup(this))
{
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(kShadow + 4, kShadow + 4, kShadow + 4, kShadow + 4);
    row->setSpacing(2);
    for (const auto& label : labels)
    {
        auto* tab = new QPushButton(label, this);
        tab->setObjectName(QStringLiteral("glassTab"));
        tab->setCheckable(true);
        tab->setCursor(Qt::PointingHandCursor);
        m_group->addButton(tab, m_group->buttons().size());
        row->addWidget(tab);
    }
    setCurrentIndex(0);
    m_slide.setDuration(340);
    m_slide.setStartValue(0.0);
    m_slide.setEndValue(1.0);
    connect(&m_slide, &QVariantAnimation::valueChanged, this,
            [this]() { update(); });
    // « relache » arrive avant « coche » : la pastille part de l ancien onglet.
    connect(m_group, &QButtonGroup::buttonToggled, this,
            [this](QAbstractButton* tab, bool checked) {
                if (!checked)
                {
                    slide(tab->geometry());
                }
            });
    connect(m_group, &QButtonGroup::idClicked, this, &GlassTabs::activated);
}

int GlassTabs::currentIndex() const
{
    return m_group->checkedId();
}

void GlassTabs::setCurrentIndex(int index)
{
    if (auto* tab = m_group->button(index))
    {
        tab->setChecked(true);
    }
}

void GlassTabs::slide(const QRectF& from)
{
    m_slide.stop();
    if (isVisible() && AnyMCStyle::animationsEnabled())
    {
        m_from = from;
        m_slide.start();
    }
    update();
}

QRectF GlassTabs::pill() const
{
    const auto* tab = m_group->checkedButton();
    const QRectF to = tab ? QRectF(tab->geometry()) : QRectF();
    if (m_slide.state() != QAbstractAnimation::Running)
    {
        return to;
    }
    // Le bord avant arrive avant le bord arriere, comme une goutte.
    const qreal t = m_slide.currentValue().toReal();
    const qreal front = QEasingCurve(QEasingCurve::OutQuint).valueForProgress(t);
    const qreal back = QEasingCurve(QEasingCurve::OutCubic).valueForProgress(t);
    const bool right = to.left() > m_from.left();
    QRectF pill = to;
    pill.setLeft(m_from.left() +
                 (to.left() - m_from.left()) * (right ? back : front));
    pill.setRight(m_from.right() +
                  (to.right() - m_from.right()) * (right ? front : back));
    return pill;
}

void GlassTabs::paintEvent(QPaintEvent* event)
{
    GlassPanel::paintEvent(event);
    const QRectF shape = pill();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0xdc, 0xb7, 0x5f));
    painter.drawRoundedRect(shape, shape.height() / 2, shape.height() / 2);
}

#include "moc_GlassTabs.cpp"
