#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QThread>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    const auto calls = qEnvironmentVariable("SAMO_TEST_ADB_CALLS");
    if (!calls.isEmpty()) {
        QFile log(calls);
        if (!log.open(QIODevice::WriteOnly | QIODevice::Append)) {
            return 1;
        }
        log.write(args.mid(1).join(QLatin1Char(' ')).toUtf8() + '\n');
    }
    if (args.contains(QStringLiteral("devices"))) {
        QFile out;
        out.open(stdout, QIODevice::WriteOnly);
        out.write(
            "List of devices attached\nREAL001 device usb:1-2 product:SAMO\n192.168.1.2:5555 device product:SAMO\n");
        return 0;
    }
    if (args.contains(QStringLiteral("COLLECT")) || args.contains(QStringLiteral("REQUIRED-FAIL"))) {
        if (args.contains(QStringLiteral("dmesg")) || args.contains(QStringLiteral("REQUIRED-FAIL"))) {
            return 1;
        }
        if (args.contains(QStringLiteral("pull"))) {
            auto local = args.last();
            if (args.contains(QStringLiteral("/data/camera"))) {
                if (QFileInfo(local).isDir()) {
                    local = QDir(local).filePath(QStringLiteral("camera"));
                }
                for (const auto& name :
                     {QStringLiteral("usb_disconnect.log"), QStringLiteral("log/nested/session log.txt"),
                      QStringLiteral(".hidden-log"), QStringLiteral(".hidden/nested.log")}) {
                    const auto path = QDir(local).filePath(name);
                    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
                        return 1;
                    }
                    QFile file(path);
                    if (!file.open(QIODevice::WriteOnly) || file.write("test diagnostics\n") != 17) {
                        return 1;
                    }
                }
                return QDir().mkpath(QDir(local).filePath(QStringLiteral("empty-subdir"))) ? 0 : 1;
            }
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
