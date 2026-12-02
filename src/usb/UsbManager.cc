#include "UsbManager.h"

#include <libusb.h>

#include <QtConcurrent/QtConcurrent>
#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QScopeGuard>
#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#ifdef Q_OS_WIN
// clang-format off: Windows types must precede dependent SDK headers.
#include <windows.h>
#include <dbt.h>
// clang-format on
#endif

UsbManager::UsbManager(QObject* parent)
    : QObject(parent)
{
    _poll.setInterval(2000);
    _debounce.setInterval(200);
    _debounce.setSingleShot(true);
    connect(&_poll, &QTimer::timeout, this, &UsbManager::refresh);
    connect(&_debounce, &QTimer::timeout, this, &UsbManager::refresh);
    connect(&_scan, &QFutureWatcher<ScanResult>::finished, this, [this] {
        _scanPending = false;
        if (!_monitoring) {
            return;
        }
        if (_scanGeneration != _generation) {
            refresh();
            return;
        }
        const auto result = _scan.result();
        if (!result.error.isEmpty()) {
            _hasSnapshot = false;
            emit discoveryFailed(result.error);
            return;
        }
        if (!_hasSnapshot || result.devices != _last) {
            _hasSnapshot = true;
            _last = result.devices;
            emit devicesChanged(_last);
        }
    });
}

UsbManager::~UsbManager()
{
    stopMonitoring();
    _scan.waitForFinished();
}

void UsbManager::startMonitoring(const QJsonObject& profile)
{
    stopMonitoring();
    _profile = profile;
    _monitoring = true;
    _hasSnapshot = false;
#ifdef Q_OS_WIN
    QCoreApplication::instance()->installNativeEventFilter(this);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    const auto windows = QGuiApplication::topLevelWindows();
    if (!windows.isEmpty()) {
        const auto hwnd = reinterpret_cast<HWND>(windows.first()->winId());
        _notification = RegisterDeviceNotificationW(hwnd, &filter,
                                                    DEVICE_NOTIFY_WINDOW_HANDLE | DEVICE_NOTIFY_ALL_INTERFACE_CLASSES);
    }
#endif
    refresh();
    _poll.start();
}

void UsbManager::stopMonitoring()
{
    _monitoring = false;
    ++_generation;
    _poll.stop();
    _debounce.stop();
#ifdef Q_OS_WIN
    if (_notification) {
        UnregisterDeviceNotification(_notification);
    }
    _notification = nullptr;
    if (QCoreApplication::instance()) {
        QCoreApplication::instance()->removeNativeEventFilter(this);
    }
#endif
}

void UsbManager::refresh()
{
    if (!_monitoring || _scanPending) {
        return;
    }
    _scanPending = true;
    _scanGeneration = _generation;
    const auto profile = _profile;
    _scan.setFuture(QtConcurrent::run([profile] { return _enumerate(profile); }));
}

bool UsbManager::nativeEventFilter(const QByteArray&, void* message, qintptr*)
{
#ifdef Q_OS_WIN
    if (_monitoring && static_cast<MSG*>(message)->message == WM_DEVICECHANGE) {
        _debounce.start();
    }
#else
    Q_UNUSED(message)
#endif
    return false;
}

bool UsbManager::matchesDevice(quint16 vid, quint16 pid, const QJsonObject& profile)
{
    bool valid = false;
    const auto expectedVid = profile.value(QStringLiteral("vid")).toString().toUShort(&valid, 16);
    if (!valid || vid != expectedVid) {
        return false;
    }
    auto pids = profile.value(QStringLiteral("pids")).toArray();
    if (!profile.contains(QStringLiteral("pids"))) {
        pids.append(profile.value(QStringLiteral("pid")));
    }
    for (const auto& value : pids) {
        const auto expectedPid = value.toString().toUShort(&valid, 16);
        if (valid && pid == expectedPid) {
            return true;
        }
    }
    return false;
}

UsbManager::ScanResult UsbManager::_enumerate(const QJsonObject& profile)
{
    ScanResult result;
    libusb_context* context = nullptr;
    int error = libusb_init(&context);
    if (error != LIBUSB_SUCCESS) {
        result.error = tr("USB discovery could not start (%1).").arg(QString::fromLatin1(libusb_error_name(error)));
        return result;
    }
    const auto releaseContext = qScopeGuard([context] { libusb_exit(context); });
    libusb_device** devices = nullptr;
    const auto count = libusb_get_device_list(context, &devices);
    if (count < 0) {
        result.error =
            tr("USB devices could not be enumerated (%1).").arg(QString::fromLatin1(libusb_error_name(int(count))));
        return result;
    }
    const auto releaseDevices = qScopeGuard([devices] { libusb_free_device_list(devices, 1); });
    for (ssize_t i = 0; i < count; ++i) {
        libusb_device_descriptor descriptor{};
        if (libusb_get_device_descriptor(devices[i], &descriptor) != LIBUSB_SUCCESS ||
            !matchesDevice(descriptor.idVendor, descriptor.idProduct, profile)) {
            continue;
        }
        result.devices.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("USB:%1:%2")
                                                                     .arg(libusb_get_bus_number(devices[i]))
                                                                     .arg(libusb_get_device_address(devices[i]))},
                                          {QStringLiteral("vid"), descriptor.idVendor},
                                          {QStringLiteral("pid"), descriptor.idProduct}});
    }
    return result;
}
