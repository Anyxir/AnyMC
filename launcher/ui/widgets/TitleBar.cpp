#include "TitleBar.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QVariantAnimation>
#include <QWindow>
#include <qpa/qplatformwindow_p.h>

#include <windows.h>
#include <windowsx.h>

#include "ui/themes/AnyMCStyle.h"

/*! Bouton de fenetre : trait fin, fond rond qui s allume au survol. */
class CaptionButton : public QAbstractButton
{
public:
    enum Glyph
    {
        Minimize,
        Maximize,
        Close
    };

    CaptionButton(Glyph glyph, const QString& name, QWidget* parent)
        : QAbstractButton(parent), m_glyph(glyph)
    {
        setFixedSize(40, 30);
        setFocusPolicy(Qt::NoFocus);
        setToolTip(name);
        setAccessibleName(name);
        for (auto* animation : { &m_hover, &m_morph })
        {
            animation->setDuration(140);
            animation->setStartValue(0.0);
            animation->setEndValue(1.0);
            animation->setEasingCurve(QEasingCurve::OutCubic);
            connect(animation, &QVariantAnimation::valueChanged, this,
                    [this]() { update(); });
        }
    }

    void setLit(bool lit)
    {
        if (lit != m_lit)
        {
            m_lit = lit;
            play(m_hover, lit);
        }
    }

    /*! Agrandir devient Restaurer. */
    void setRestore(bool restore)
    {
        if (restore != m_restore)
        {
            m_restore = restore;
            play(m_morph, restore);
        }
    }

protected:
    void enterEvent(QEnterEvent*) override
    {
        setLit(true);
    }
    void leaveEvent(QEvent*) override
    {
        setLit(false);
    }

    void paintEvent(QPaintEvent*) override
    {
        const qreal lit = m_hover.currentValue().toReal();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QColor base = m_glyph == Close ? QColor(224, 108, 96)
                                       : QColor(255, 240, 210);
        base.setAlpha(int((m_glyph == Close ? 210 : 30) * lit));
        painter.setPen(Qt::NoPen);
        painter.setBrush(base);
        painter.drawRoundedRect(rect().adjusted(2, 1, -2, -1), 14, 14);

        const QColor ink = m_lit              ? QColor(0xf6, 0xf1, 0xe7)
                           : isActiveWindow() ? QColor(0xc9, 0xc0, 0xb0)
                                              : QColor(0x7d, 0x74, 0x68);
        painter.setPen(QPen(ink, 1.3, Qt::SolidLine, Qt::RoundCap,
                            Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.translate(QRectF(rect()).center());
        if (m_glyph == Minimize)
        {
            painter.drawLine(QPointF(-4.5, 0), QPointF(4.5, 0));
        }
        else if (m_glyph == Close)
        {
            // Un quart de tour au survol.
            painter.rotate(90 * lit);
            painter.drawLine(QPointF(-4, -4), QPointF(4, 4));
            painter.drawLine(QPointF(-4, 4), QPointF(4, -4));
        }
        else
        {
            const qreal back = 2.5 * m_morph.currentValue().toReal();
            painter.drawRoundedRect(
                QRectF(-4.5, -4.5 + back, 9 - back, 9 - back), 2, 2);
            if (back > 0)
            {
                painter.drawPolyline(QPolygonF({ QPointF(-4.5 + back, -4.5),
                                                 QPointF(4.5, -4.5),
                                                 QPointF(4.5, 4.5 - back) }));
            }
        }
    }

private:
    void play(QVariantAnimation& animation, bool forward)
    {
        animation.setDirection(forward ? QAbstractAnimation::Forward
                                       : QAbstractAnimation::Backward);
        if (animation.state() != QAbstractAnimation::Running)
        {
            animation.start();
        }
        if (!AnyMCStyle::animationsEnabled())
        {
            animation.setCurrentTime(forward ? animation.duration() : 0);
        }
    }

    Glyph m_glyph;
    bool m_lit = false;
    bool m_restore = false;
    QVariantAnimation m_hover;
    QVariantAnimation m_morph;
};

namespace
{
/*! Epaisseur du bord de redimensionnement, en pixels de l ecran. */
int frameThickness(HWND window)
{
    const UINT dpi = GetDpiForWindow(window);
    return GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) +
           GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}
}  // namespace

TitleBar::TitleBar(QWidget* window, QWidget* parent)
    : QWidget(parent), m_window(window)
{
    setFixedHeight(kHeight);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(16, 3, 6, 3);
    row->setSpacing(0);
    m_title = new QLabel(window->windowTitle(), this);
    m_title->setObjectName(QStringLiteral("titleBarText"));
    // Un nom long ne doit pas elargir la fenetre.
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    row->addWidget(m_title, 1);
    m_minimize =
        new CaptionButton(CaptionButton::Minimize, tr("Réduire"), this);
    m_maximize =
        new CaptionButton(CaptionButton::Maximize, tr("Agrandir"), this);
    m_close = new CaptionButton(CaptionButton::Close, tr("Fermer"), this);
    for (auto* button : { m_minimize, m_maximize, m_close })
    {
        row->addWidget(button);
    }
    connect(m_minimize, &QAbstractButton::clicked, window,
            &QWidget::showMinimized);
    connect(m_maximize, &QAbstractButton::clicked, this,
            &TitleBar::toggleMaximized);
    connect(m_close, &QAbstractButton::clicked, window, &QWidget::close);

    window->installEventFilter(this);
    qApp->installNativeEventFilter(this);
    claimFrame();
}

TitleBar::~TitleBar()
{
    qApp->removeNativeEventFilter(this);
}

void TitleBar::claimFrame()
{
    m_native = m_window->winId();
    auto* handle = reinterpret_cast<HWND>(m_native);
    // Qt doit savoir que la barre a disparu, sinon la fenetre rendue a sa
    // taille enregistree grandirait d une barre a chaque demarrage.
    RECT frame{ 0, 0, 0, 0 };
    AdjustWindowRectExForDpi(&frame, GetWindowLongW(handle, GWL_STYLE), FALSE,
                             GetWindowLongW(handle, GWL_EXSTYLE),
                             GetDpiForWindow(handle));
    if (auto* native = m_window->windowHandle()
                           ->nativeInterface<
                               QNativeInterface::Private::QWindowsWindow>())
    {
        native->setCustomMargins(QMargins(0, frame.top, 0, 0));
    }
    SetWindowPos(handle, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOACTIVATE);
}

void TitleBar::toggleMaximized()
{
    if (m_window->isMaximized())
    {
        m_window->showNormal();
    }
    else
    {
        m_window->showMaximized();
    }
}

void TitleBar::sync()
{
    const bool maximized = m_window->isMaximized();
    const QString name = maximized ? tr("Restaurer") : tr("Agrandir");
    m_maximize->setRestore(maximized);
    m_maximize->setToolTip(name);
    m_maximize->setAccessibleName(name);
    setVisible(!m_window->isFullScreen());
}

bool TitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != m_window)
    {
        return false;
    }
    switch (event->type())
    {
        case QEvent::WindowTitleChange:
            m_title->setText(m_window->windowTitle());
            break;
        case QEvent::WindowStateChange:
            sync();
            break;
        case QEvent::WinIdChange:
            if (m_window->internalWinId())
            {
                claimFrame();
            }
            break;
        case QEvent::ActivationChange:
            m_title->setEnabled(m_window->isActiveWindow());
            for (auto* button : { m_minimize, m_maximize, m_close })
            {
                button->update();
            }
            break;
        default:
            break;
    }
    return false;
}

bool TitleBar::nativeEventFilter(const QByteArray&, void* message,
                                 qintptr* result)
{
    const auto* msg = static_cast<MSG*>(message);
    if (!m_window || msg->hwnd != reinterpret_cast<HWND>(m_native))
    {
        return false;
    }
    switch (msg->message)
    {
        case WM_NCCALCSIZE:
        {
            if (!result || !msg->wParam || m_window->isFullScreen())
            {
                return false;
            }
            auto& client =
                reinterpret_cast<NCCALCSIZE_PARAMS*>(msg->lParam)->rgrc[0];
            const LONG top = client.top;
            DefWindowProcW(msg->hwnd, msg->message, msg->wParam, msg->lParam);
            // Agrandie, la fenetre deborde de l ecran de l epaisseur du bord.
            client.top =
                top + (IsZoomed(msg->hwnd) ? frameThickness(msg->hwnd) : 0);
            *result = 0;
            return true;
        }
        case WM_NCHITTEST:
        {
            if (!result)
            {
                return false;
            }
            const LRESULT border = DefWindowProcW(msg->hwnd, msg->message,
                                                  msg->wParam, msg->lParam);
            if (border != HTCLIENT)
            {
                *result = border;
                return true;
            }
            if (!isVisible())
            {
                return false;
            }
            POINT at{ GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam) };
            ScreenToClient(msg->hwnd, &at);
            if (!IsZoomed(msg->hwnd) && at.y < frameThickness(msg->hwnd) / 2)
            {
                *result = HTTOP;
                return true;
            }
            const QPoint pos =
                (QPointF(at.x, at.y) / m_window->devicePixelRatioF()).toPoint();
            if (pos.y() >= mapTo(m_window, QPoint(0, height())).y())
            {
                return false;
            }
            const auto* child = m_window->childAt(pos);
            if (child == m_maximize)
            {
                // Windows propose alors ses dispositions d ancrage.
                *result = HTMAXBUTTON;
                return true;
            }
            if (qobject_cast<const QAbstractButton*>(child))
            {
                return false;
            }
            *result = HTCAPTION;
            return true;
        }
        // Agrandir est « hors client » : Qt n y voit ni survol ni clic. Ces
        // messages viennent de la file d attente, sans place pour une reponse.
        case WM_NCMOUSEMOVE:
            m_maximize->setLit(msg->wParam == HTMAXBUTTON);
            return false;
        case WM_NCMOUSELEAVE:
        case WM_MOUSEMOVE:
            m_maximize->setLit(false);
            return false;
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
        case WM_NCLBUTTONUP:
            if (msg->wParam != HTMAXBUTTON)
            {
                return false;
            }
            if (msg->message == WM_NCLBUTTONUP)
            {
                toggleMaximized();
            }
            return true;
        default:
            return false;
    }
}

#include "moc_TitleBar.cpp"
