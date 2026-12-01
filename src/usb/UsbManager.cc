#include "UsbManager.h"

#include <libusb.h>

#include <QtCore/QCoreApplication>
#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#ifdef Q_OS_WIN
// clang-format off: Windows types must precede dependent SDK headers.
#include <windows.h>
#include <dbt.h>
#include <setupapi.h>
#include <cfgmgr32.h>
// clang-format on
#endif
UsbManager::UsbManager(QObject* parent)
    : QObject(parent)
{
    _poll.setInterval(2000);
    _debounce.setInterval(200);
    _debounce.setSingleShot(true);
    auto refresh = [this] {
        auto devices = enumerateDevices();
        if (devices != _last) {
            _last = devices;
            emit devicesChanged(devices);
        }
    };
    connect(&_poll, &QTimer::timeout, this, refresh);
    connect(&_debounce, &QTimer::timeout, this, refresh);
}

UsbManager::~UsbManager()
{
    stopMonitoring();
}

void UsbManager::startMonitoring(const QJsonObject& profile)
{
    _profile = profile;
#ifdef Q_OS_WIN
    QCoreApplication::instance()->installNativeEventFilter(this);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    // Native filter + bounded polling; notification registration is completed against the GUI HWND.
    HWND hwnd = nullptr;
    const auto windows = QGuiApplication::topLevelWindows();
    if (!windows.isEmpty()) {
        hwnd = reinterpret_cast<HWND>(windows.first()->winId());
    }
    if (hwnd) {
        _notification = RegisterDeviceNotificationW(hwnd, &filter,
                                                    DEVICE_NOTIFY_WINDOW_HANDLE | DEVICE_NOTIFY_ALL_INTERFACE_CLASSES);
    }
#endif
    _last = enumerateDevices();
    emit devicesChanged(_last);
    _poll.start();
}

void UsbManager::stopMonitoring()
{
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

bool UsbManager::nativeEventFilter(const QByteArray&, void* message, qintptr*)
{
#ifdef Q_OS_WIN
    if (static_cast<MSG*>(message)->message == WM_DEVICECHANGE) {
        _debounce.start();
    }
#else
    Q_UNUSED(message)
#endif
    return false;
}

QVariantList UsbManager::enumerateDevices() const
{
    QVariantList result;
    // libusb is supplementary: a driver-less Windows device may not be visible here.
    libusb_context* context = nullptr;
    if (libusb_init(&context) == 0) {
        libusb_device** devices = nullptr;
        const auto count = libusb_get_device_list(context, &devices);
        for (ssize_t i = 0; i < count; ++i) {
            libusb_device_descriptor descriptor{};
            libusb_get_device_descriptor(devices[i], &descriptor);
        }
        if (count >= 0) {
            libusb_free_device_list(devices, 1);
        }
        libusb_exit(context);
    }
#ifdef Q_OS_WIN
    const auto vid = _profile.value(QStringLiteral("vid")).toString().mid(2);
    const auto pid = _profile.value(QStringLiteral("pid")).toString().mid(2);
    const int interfaceNumber = _profile.value(QStringLiteral("adbInterfaceNumber")).toInt(-1);
    if (interfaceNumber < 0) {
        return result;
    }
    const QString expected =
        QStringLiteral("VID_%1&PID_%2&MI_%3")
            .arg(vid, pid, QString::number(interfaceNumber, 16).rightJustified(2, QLatin1Char('0')))
            .toUpper();
    HDEVINFO list = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
    if (list == INVALID_HANDLE_VALUE) {
        return result;
    }
    SP_DEVINFO_DATA data{};
    data.cbSize = sizeof(data);
    for (DWORD index = 0; SetupDiEnumDeviceInfo(list, index, &data); ++index) {
        wchar_t id[4096]{};
        if (!SetupDiGetDeviceInstanceIdW(list, &data, id, 4096, nullptr)) {
            continue;
        }
        const QString instance = QString::fromWCharArray(id);
        if (!instance.toUpper().contains(expected)) {
            continue;
        }
        ULONG status = 0, problem = 0;
        const bool validStatus = CM_Get_DevNode_Status(&status, &problem, data.DevInst, 0) == CR_SUCCESS;
        const bool missing = !validStatus || (status & DN_HAS_PROBLEM) || !(status & DN_DRIVER_LOADED);
        // Resolve serial from composite parent; generated location IDs containing '&' are ambiguous.
        DEVINST parent;
        wchar_t parentId[4096]{};
        QString serial;
        if (CM_Get_Parent(&parent, data.DevInst, 0) == CR_SUCCESS &&
            CM_Get_Device_IDW(parent, parentId, 4096, 0) == CR_SUCCESS) {
            auto tail = QString::fromWCharArray(parentId).section(QLatin1Char('\\'), -1);
            if (!tail.contains(QLatin1Char('&'))) {
                serial = tail;
            }
        }
        result.append(QVariantMap{{QStringLiteral("id"), instance},
                                  {QStringLiteral("serial"), serial},
                                  {QStringLiteral("driverMissing"), missing},
                                  {QStringLiteral("problemCode"), uint(problem)}});
    }
    SetupDiDestroyDeviceInfoList(list);
#endif
    return result;
}
