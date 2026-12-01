#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QThread>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.contains(QStringLiteral("devices"))) {
        QFile out;
        out.open(stdout, QIODevice::WriteOnly);
        out.write("List of devices attached\nREAL001 device usb:1-2 product:SAMO\nNETWORK device product:SAMO\n");
        return 0;
    }
    if (args.contains(QStringLiteral("COLLECT")) || args.contains(QStringLiteral("REQUIRED-FAIL"))) {
        if (args.contains(QStringLiteral("/data/camera/usb_disconnect.log")) ||
            args.contains(QStringLiteral("REQUIRED-FAIL"))) {
            return 1;
        }
        if (args.contains(QStringLiteral("pull"))) {
            const auto local = args.last();
            QDir().mkpath(QFileInfo(local).absolutePath());
            QFile f(local);
            if (!f.open(QIODevice::WriteOnly)) {
                return 1;
            }
            f.write("test diagnostics\n");
            return 0;
        }
        QFile out;
        out.open(stdout, QIODevice::WriteOnly);
        out.write("read-only system diagnostics\n");
        return 0;
    }
    if (args.contains(QStringLiteral("-s")) && args.contains(QStringLiteral("REAL001"))) {
        if (args.contains(QStringLiteral("cat"))) {
            QFile out;
            out.open(stdout, QIODevice::WriteOnly);
            out.write("PRODUCTNAME=SAMO\nPRODUCTBRAND=ACSL\nSDK_VERSION=1.6.2\n");
            return 0;
        }
        QThread::msleep(5000);
        return 0;
    }
    return 2;
}
