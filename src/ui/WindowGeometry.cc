#include "WindowGeometry.h"

#include <memory>

#include <QtCore/QTimer>
#include <QtCore/QVariant>
#include <QtGui/QScreen>
#include <QtGui/QWindow>

QRect WindowGeometry::constrainFrame(const QRect& available, const QRect& frame, const QSize& minimumClient,
                                     const QMargins& margins)
{
    if (!available.isValid()) {
        return frame;
    }
    const int inset = qMin(8, qMax(0, (qMin(available.width(), available.height()) - 1) / 2));
    const QRect work = available.adjusted(inset, inset, -inset, -inset);
    const QSize border(margins.left() + margins.right(), margins.top() + margins.bottom());
    const QSize minimum = (minimumClient + border).boundedTo(work.size());
    const QSize size = frame.size().expandedTo(minimum).boundedTo(work.size());
    const QPoint position(qBound(work.left(), frame.left(), work.right() - size.width() + 1),
                          qBound(work.top(), frame.top(), work.bottom() - size.height() + 1));
    return QRect(position, size);
}

void WindowGeometry::_fit(QWindow* window, bool center)
{
    if (!window || !window->screen() || window->windowState() != Qt::WindowNoState) {
        return;
    }
    const auto available = window->screen()->availableGeometry();
    const auto margins = window->frameMargins();
    const QSize border(margins.left() + margins.right(), margins.top() + margins.bottom());
    const auto preferredMinimum = window->property("_samoMinimumClientSize").toSize();
    QRect frame(window->framePosition(), window->size() + border);
    if (center) {
        frame.moveCenter(available.center());
    }
    const auto target = constrainFrame(available, frame, preferredMinimum, margins);
    const auto client = (target.size() - border).expandedTo(QSize(1, 1));
    window->setMinimumSize(preferredMinimum.boundedTo(client));
    window->resize(client);
    window->setFramePosition(target.topLeft());
}

void WindowGeometry::install(QWindow* window)
{
    if (!window) {
        return;
    }
    window->setProperty("_samoMinimumClientSize", window->minimumSize());
    const auto connection = std::make_shared<QMetaObject::Connection>();
    const auto watchScreen = [window, connection](QScreen* screen) {
        QObject::disconnect(*connection);
        if (screen) {
            *connection =
                QObject::connect(screen, &QScreen::availableGeometryChanged, window, [window] { _fit(window, false); });
        }
        _fit(window, false);
    };
    QObject::connect(window, &QWindow::screenChanged, window, watchScreen);
    QObject::connect(window, &QWindow::windowStateChanged, window, [window](Qt::WindowState state) {
        if (state == Qt::WindowNoState) {
            QTimer::singleShot(0, window, [window] { _fit(window, false); });
        }
    });
    watchScreen(window->screen());
    QTimer::singleShot(0, window, [window] { _fit(window, true); });
}
