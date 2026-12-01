#include "AdbManager.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>

#include "core/ConfigManager.h"

AdbManager::AdbManager(QObject* parent, const QString& executable)
    : QObject(parent)
{
#ifdef Q_OS_WIN
    _executable = QCoreApplication::applicationDirPath() + QStringLiteral("/tools/adb/adb.exe");
#else
    _executable = QCoreApplication::applicationDirPath() + QStringLiteral("/tools/adb/adb");
#endif
    if (!executable.isEmpty()) {
        _executable = executable;  // Test injection only, never sourced from customer input.
    }
    _timeout.setSingleShot(true);
    connect(&_timeout, &QTimer::timeout, this,
            [this] { _complete(false, tr("ADB operation timed out. Check the cable and device.")); });
    connect(&_process, &QProcess::readyReadStandardOutput, this, [this] {
        _output += _process.readAllStandardOutput();
        if (_output.size() > 4 * 1024 * 1024) {
            _complete(false, tr("Diagnostic output exceeded the allowed size."));
        }
    });
    connect(&_process, &QProcess::readyReadStandardError, this, [this] {
        _errors += _process.readAllStandardError();
        if (_errors.size() > 1024 * 1024) {
            _complete(false, tr("ADB error output exceeded the allowed size."));
        }
    });
    connect(&_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            _complete(false, tr("Bundled ADB could not start. Check the application installation."));
        }
    });
    connect(&_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int code, QProcess::ExitStatus status) {
                _output += _process.readAllStandardOutput();
                _errors += _process.readAllStandardError();
                const auto pending = _pendingError;
                _complete(pending.isEmpty() && code == 0 && status == QProcess::NormalExit,
                          pending.isEmpty()
                              ? tr("ADB operation failed. Check connection, authorization and read permissions.")
                              : pending);
            });
}

quint64 AdbManager::_run(const QStringList& args, int timeoutMs)
{
    if (_active || _process.state() != QProcess::NotRunning) {
        return 0;
    }
    const quint64 request = ++_id;
    _active = true;
    _output.clear();
    _errors.clear();
    _pendingError.clear();
    if (!QFileInfo(_executable).isAbsolute() || !QFileInfo::exists(_executable)) {
        QTimer::singleShot(0, this, [this, request] {
            if (_active && request == _id) {
                _complete(false, tr("Bundled ADB is missing. Reinstall the approved application package."));
            }
        });
        return request;
    }
    // An inherited remote ADB server setting must never redirect customer diagnostics.
    auto environment = QProcessEnvironment::systemEnvironment();
    for (const auto& key : {QStringLiteral("ADB_SERVER_SOCKET"), QStringLiteral("ANDROID_ADB_SERVER_PORT"),
                            QStringLiteral("ADB_SERVER_PORT")}) {
        environment.remove(key);
    }
    _process.setProcessEnvironment(environment);
    _process.setProgram(_executable);
    _process.setArguments(args);
    _timeout.start(timeoutMs);
    _process.start();
    return request;
}

void AdbManager::_complete(bool ok, const QString& error)
{
    if (!_active) {
        return;
    }
    _timeout.stop();
    if (_process.state() != QProcess::NotRunning) {
        _pendingError = error;
        _process.kill();
        return;  // Publish completion only after the child has actually stopped.
    }
    _active = false;
    _pendingError.clear();
    emit finished(_id, ok, _output, ok ? QString() : error);
}

void AdbManager::cancel()
{
    if (_active) {
        _complete(false, tr("Operation cancelled."));
    }
}

quint64 AdbManager::listDevices()
{
    return _run({QStringLiteral("devices"), QStringLiteral("-l")}, 10000);
}

quint64 AdbManager::verifyDevice(const QString& serial)
{
    if (serial.isEmpty()) {
        return 0;
    }
    return _run({QStringLiteral("-s"), serial, QStringLiteral("shell"), QStringLiteral("cat"),
                 QStringLiteral("/etc/aerora-version")},
                10000);
}

quint64 AdbManager::executeShell(const QString& serial, const QStringList& args, int timeoutMs)
{
    if (serial.isEmpty() || !ConfigManager::allowedCommand(args)) {
        return 0;
    }
    QStringList command{QStringLiteral("-s"), serial, QStringLiteral("shell")};
    command.append(args);
    return _run(command, timeoutMs);
}

quint64 AdbManager::pull(const QString& serial, const QString& remote, const QString& local, int timeoutMs)
{
    if (serial.isEmpty() || !QStringList{QStringLiteral("/etc/aerora-version"), QStringLiteral("/data/camera/log"),
                                         QStringLiteral("/data/camera/usb_disconnect.log")}
                                 .contains(remote)) {
        return 0;
    }
    return _run({QStringLiteral("-s"), serial, QStringLiteral("pull"), remote, local}, timeoutMs);
}

QStringList AdbManager::usbSerials(const QByteArray& output)
{
    QStringList serials;
    for (const auto& line : QString::fromUtf8(output).split(QLatin1Char('\n'))) {
        const auto columns = line.simplified().split(QLatin1Char(' '));
        if (columns.size() >= 3 && columns.at(1) == QStringLiteral("device") && line.contains(QStringLiteral("usb:"))) {
            serials.append(columns.first());
        }
    }
    return serials;
}

bool AdbManager::matchesUsbTransport(const QString& line, const QString& physicalSerial, bool windowsNativeMapping)
{
    const auto columns = line.simplified().split(QLatin1Char(' '));
    if (columns.size() < 2 || columns.first() != physicalSerial || columns.at(1) != QStringLiteral("device")) {
        return false;
    }
    if (line.contains(QStringLiteral("usb:"))) {
        return true;
    }
    // Native Windows ADB omits devpath. Only accept the exact serial already resolved
    // from the selected physical SetupAPI devnode; TCP/mDNS and emulator names cannot qualify.
    static const QRegularExpression physicalName(QStringLiteral("^[A-Za-z0-9_-]+$"));
    return windowsNativeMapping && physicalName.match(physicalSerial).hasMatch() &&
           !physicalSerial.startsWith(QStringLiteral("emulator-"));
}
