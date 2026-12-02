#pragma once

#include <QtCore/QMargins>
#include <QtCore/QRect>
#include <QtCore/QSize>

class QWindow;

/// Keeps native window frames inside the usable desktop without covering a taskbar.
class WindowGeometry final
{
public:
    static QRect constrainFrame(const QRect& available, const QRect& frame, const QSize& minimumClient,
                                const QMargins& margins);
    static void install(QWindow* window);

private:
    static void _fit(QWindow* window, bool center);
};
