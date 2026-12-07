#include "inputregion.h"

#include <QEvent>

#include <KWindowEffects>
#include <KWindowInfo>
#include <KWindowSystem>
#include <kwindowsystem_version.h>
// KX11Extras split out of KWindowSystem in KF5 5.101; older Plasma 5 needs the KWindowSystem API.
#if KWINDOWSYSTEM_VERSION >= QT_VERSION_CHECK(5, 101, 0)
#include <KX11Extras>
#endif
#include <QPainterPath>
#include <QRegion>
#include <QTimer>
#include <QX11Info>

#include <X11/Xlib.h>
#include <X11/extensions/shape.h>

InputRegion::InputRegion(QObject *parent)
    : QObject(parent)
{
    // KWin restarting, crashing or being suspended (Alt+Shift+F12) turns compositing off for a while.
    // Go by the signal's value: compositingActive() can still give the old state while it is sent.
    m_composited = KWindowSystem::compositingActive();
    connect(KWindowSystem::self(), &KWindowSystem::compositingChanged, this, [this](bool active) {
        m_composited = active;
        applyShape();
    });
    m_keepAboveTimer.setSingleShot(true);
    m_keepAboveTimer.setInterval(50);
    connect(&m_keepAboveTimer, &QTimer::timeout, this, [this] { keepAbovePanels(m_inputWindow.data()); });
#if KWINDOWSYSTEM_VERSION >= QT_VERSION_CHECK(5, 101, 0)
    connect(KX11Extras::self(), &KX11Extras::stackingOrderChanged, this, &InputRegion::scheduleKeepAbovePanels);
    connect(KX11Extras::self(), &KX11Extras::windowChanged, this,
            [this](WId, NET::Properties properties, NET::Properties2) {
                if (properties & NET::WMWindowType)
                    scheduleKeepAbovePanels();
            });
#else
    connect(KWindowSystem::self(), &KWindowSystem::stackingOrderChanged, this, &InputRegion::scheduleKeepAbovePanels);
    using WindowChanged = void (KWindowSystem::*)(WId, NET::Properties, NET::Properties2);
    connect(KWindowSystem::self(), static_cast<WindowChanged>(&KWindowSystem::windowChanged), this,
            [this](WId, NET::Properties properties, NET::Properties2) {
                if (properties & NET::WMWindowType)
                    scheduleKeepAbovePanels();
            });
#endif
}

QRect InputRegion::maskRect(const QRectF &rect)
{
    const QRect r = rect.toAlignedRect();
    return r.isEmpty() ? QRect(r.topLeft(), QSize(1, 1)) : r;
}

void InputRegion::set(QWindow *window, const QRectF &rect)
{
    if (window && window != m_pointerWindow) {
        if (m_pointerWindow)
            m_pointerWindow->removeEventFilter(this);
        m_pointerWindow = window;
        window->installEventFilter(this);
    }
    if (!window || !QX11Info::isPlatformX11())
        return;
    // Only the input shape: QWindow::setMask on X11 also clips what is drawn, which would cut off
    // the pill while it grows. Device pixels, so scale by the window's ratio.
    const QRect r = maskRect(rect);
    const qreal dpr = window->devicePixelRatio();
    XRectangle xr;
    xr.x = short(r.x() * dpr);
    xr.y = short(r.y() * dpr);
    xr.width = ushort(qMax(1.0, r.width() * dpr));
    xr.height = ushort(qMax(1.0, r.height() * dpr));
    const QRect deviceRect(xr.x, xr.y, xr.width, xr.height);
    if (window == m_inputWindow && deviceRect == m_inputRect)
        return;
    m_inputWindow = window;
    m_inputRect = deviceRect;
    scheduleKeepAbovePanels();
    XShapeCombineRectangles(QX11Info::display(), window->winId(), ShapeInput, 0, 0, &xr, 1, ShapeSet, Unsorted);
    XFlush(QX11Info::display());
}

void InputRegion::setShape(QWindow *window, const QRectF &rect, qreal radius)
{
    const bool changed = window != m_shapeWindow || rect != m_shapeRect || !qFuzzyCompare(radius, m_shapeRadius);
    m_shapeWindow = window;
    m_shapeRect = rect;
    m_shapeRadius = radius;
    if (changed)
        applyShape();
}

void InputRegion::applyShape()
{
    if (!m_shapeWindow)
        return;
    if (m_composited) {
        m_shapeWindow->setMask(QRegion());
        return;
    }
    const QRegion region = roundedRegion(m_shapeRect, m_shapeRadius);
    // An empty mask would show the whole window again.
    m_shapeWindow->setMask(region.isEmpty() ? QRegion(maskRect(m_shapeRect)) : region);
}

void InputRegion::scheduleKeepAbovePanels()
{
    if (!m_keepAboveTimer.isActive())
        m_keepAboveTimer.start();
}

void InputRegion::keepAbovePanels(QWindow *window)
{
    if (!QX11Info::isPlatformX11() || !window)
        return;
    const WId id = window->winId();
#if KWINDOWSYSTEM_VERSION >= QT_VERSION_CHECK(5, 101, 0)
    const QList<WId> order = KX11Extras::stackingOrder();
#else
    const QList<WId> order = KWindowSystem::stackingOrder();
#endif
    const int index = order.indexOf(id);
    if (index < 0)
        return;
    for (int i = index + 1; i < order.size(); ++i) {
        const KWindowInfo info(order.at(i), NET::WMWindowType);
        if (info.valid() && info.windowType(NET::DockMask) == NET::Dock) {
            KWindowSystem::raiseWindow(id);
            return;
        }
    }
}

void InputRegion::setKeyboard(QWindow *window, bool on, bool exclusive)
{
    if (!window)
        return;
    window->setFlag(Qt::WindowDoesNotAcceptFocus, !on);
    m_keyboard = on;
    applyWindowType(window, m_overlay);
    // KWin won't focus a notification-type window on click, so take focus whenever the panel
    // wants the keyboard (Wayland's "on demand" has no X11 equivalent).
    Q_UNUSED(exclusive)
    if (on) {
        KWindowSystem::forceActiveWindow(window->winId());
        window->requestActivate();
    }
}

void InputRegion::setLayer(QWindow *window, bool overlay)
{
    if (!window || m_overlay == overlay)
        return;
    m_overlay = overlay;
    applyWindowType(window, overlay);
}

void InputRegion::applyWindowType(QWindow *window, bool overlay)
{
    if (!window || !QX11Info::isPlatformX11())
        return;
    const WId id = window->winId();
    // Notifications sit above Plasma's panels; on-screen displays also above full-screen windows.
    KWindowSystem::setType(id, overlay ? NET::OnScreenDisplay : NET::Notification);
    KWindowSystem::setState(id, NET::SkipTaskbar | NET::SkipPager | NET::SkipSwitcher | NET::KeepAbove | NET::Sticky);
    KWindowSystem::setOnAllDesktops(id, true);
    keepAbovePanels(window);
}

QRegion InputRegion::roundedRegion(const QRectF &rect, qreal radius)
{
    if (rect.isEmpty())
        return {};
    QPainterPath path;
    path.addRoundedRect(rect, radius, radius);
    return QRegion(path.toFillPolygon().toPolygon());
}

void InputRegion::setBlur(QWindow *window, const QRectF &rect, qreal radius, bool on)
{
    if (!window)
        return;
    const QRegion region = roundedRegion(rect, radius);
    const bool enabled = on && !region.isEmpty();
    if (window == m_blurWindow && rect == m_blurRect && qFuzzyCompare(radius, m_blurRadius) && enabled == m_blurOn)
        return;
    m_blurWindow = window;
    m_blurRect = rect;
    m_blurRadius = radius;
    m_blurOn = enabled;
    KWindowEffects::enableBlurBehind(window, enabled, region);
}

bool InputRegion::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_pointerWindow && (event->type() == QEvent::Enter || event->type() == QEvent::Leave)) {
        const bool inside = event->type() == QEvent::Enter;
        if (inside != m_pointerInside) {
            m_pointerInside = inside;
            Q_EMIT pointerInsideChanged();
        }
    }
    return QObject::eventFilter(watched, event);
}
