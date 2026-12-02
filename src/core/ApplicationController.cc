#include "ApplicationController.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QLocale>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>
#include <QtCore/QStorageInfo>
#include <QtCore/QUrl>
#include <QtCore/QUuid>
#include <QtGui/QClipboard>
#include <QtGui/QDesktopServices>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QFileDialog>

ApplicationController::ApplicationController(bool demo, const QString& directory, const QString& output,
                                             QObject* parent)
    : QObject(parent)
    , _demo(demo)
{
    _configValid = _config.load(directory);
    _outputDirectory = output.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
                                              QStringLiteral("/SAMO Customer Tools/Logs")
                                        : output;
    _status = tr("Waiting for SAMO device...");
    connect(&_usb, &UsbManager::devicesChanged, this, &ApplicationController::_onDevices);
    connect(&_adb, &AdbManager::finished, this, &ApplicationController::_onAdb);
    connect(&_driver, &DriverManager::installationFinished, this, [this](bool ok, const QString& message) {
        emit notice(tr("Driver installation"), message);
        _onDevices(_usb.enumerateDevices());
        if (!ok) {
            _deviceStatus(QStringLiteral("Error"), message);
        }
    });
    connect(&_collector, &LogCollector::progress, this, [this](int done, int total, const QString& operation) {
        _completed = done;
        _total = total;
        _operation = operation;
        emit changed();
    });
    connect(&_collector, &LogCollector::finished, this, [this](bool ok, bool warnings, const QString& error) {
        if (!ok) {
            _busy = false;
            _collectionState = _cancelled ? QStringLiteral("Cancelled") : QStringLiteral("Failed");
            _operation = error;
            _recoverUsb();
            emit changed();
            return;
        }
        _warnings = warnings;
        _collectionState = QStringLiteral("Archiving");
        _operation = tr("Creating ZIP archive...");
        auto sanitize = [](QString value) {
            value.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
            return value.left(70);
        };
        const auto filename = QStringLiteral("%1SAMO_%2_%3_%4_%5.zip")
                                  .arg(_demo ? QStringLiteral("DEMO_") : QString(), sanitize(_collectDevice.serial),
                                       sanitize(_collectDevice.firmware),
                                       QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss")),
                                       QUuid::createUuid().toString(QUuid::Id128).left(8));
        if (!QDir().mkpath(_outputDirectory) ||
            QStorageInfo(_outputDirectory).bytesAvailable() < _config.maxBytes() + 8 * 1024 * 1024) {
            _busy = false;
            _collectionState = QStringLiteral("Failed");
            _operation = tr("Cannot write archive: insufficient disk space or folder permissions.");
            _collector.cleanup();
            _recoverUsb();
            emit changed();
            return;
        }
        _archive.createArchive(_collector.workspace(), QDir(_outputDirectory).filePath(filename));
        emit changed();
    });
    connect(
        &_archive, &ArchiveManager::verifying, this,
        [this] {
            if (_cancelled) {
                return;
            }
            _collectionState = QStringLiteral("VerifyingArchive");
            _operation = tr("Verifying ZIP contents and checksums...");
            emit changed();
        },
        Qt::QueuedConnection);
    connect(&_archive, &ArchiveManager::finished, this, [this](bool ok, const QString& path, const QString& error) {
        _busy = false;
        if (_exporting) {
            _exporting = false;
            _recoverUsb();
            emit changed();
            emit notice(tr("Save archive"), _cancelled ? tr("Save cancelled. Your original ZIP remains available.")
                                            : ok       ? tr("Archive saved to %1").arg(path)
                                                       : error);
            return;
        }
        _collector.cleanup();
        if (_cancelled) {
            // A cancellation racing atomic publication may leave a valid local archive; never attach it silently.
            _collectionState = QStringLiteral("Cancelled");
            _operation = tr("Collection cancelled. Any completed archive remains in the log folder.");
        } else if (ok) {
            _archivePath = path;
            _archiveDevice = _collectDevice;
            _collectionState = _warnings ? QStringLiteral("CompletedWithWarnings") : QStringLiteral("Completed");
            _operation = _warnings
                             ? tr("Archive verified. Some optional diagnostics were unavailable; see manifest.json.")
                             : tr("Your diagnostic archive is ready and verified.");
        } else {
            _collectionState = QStringLiteral("Failed");
            _operation = error;
        }
        _recoverUsb();
        emit changed();
    });
    connect(&_mail, &EmailManager::draftResult, this, [this](const QString& state, const QString& message) {
        _emailState = state;
        emit changed();
        emit notice(tr("Email draft"), message);
    });
    _poll.setInterval(2000);
    connect(&_poll, &QTimer::timeout, this, &ApplicationController::_refreshAdb);
}

bool ApplicationController::hasArchive() const
{
    return !_archivePath.isEmpty() && QFileInfo(_archivePath).isFile();
}

QString ApplicationController::archiveName() const
{
    return QFileInfo(_archivePath).fileName();
}

QString ApplicationController::archiveSize() const
{
    return hasArchive() ? QLocale(QLocale::English).formattedDataSize(QFileInfo(_archivePath).size()) : QString();
}

bool ApplicationController::canNext() const
{
    if (!_configValid || busy()) {
        return false;
    }
    return _page == 0 ? _deviceState == QStringLiteral("Connected") : _page == 1 && hasArchive();
}

void ApplicationController::start()
{
    if (_started) {
        return;
    }
    _started = true;
    if (!_configValid) {
        _deviceStatus(QStringLiteral("Error"), _config.error());
        return;
    }
    if (_demo) {
        QTimer::singleShot(400, this, [this] { setDemoConnected(true); });
        return;
    }
#ifndef Q_OS_WIN
    _deviceStatus(QStringLiteral("Error"),
                  tr("Production mode requires Windows 10/11 x64. Launch with --demo for development."));
    return;
#endif
    if (!_config.productionReady()) {
        _deviceStatus(
            QStringLiteral("Error"),
            tr("Production USB profile is unconfirmed. Obtain the approved configuration before connecting."));
        return;
    }
    _usb.startMonitoring(_config.deviceProfile());
    _poll.start();
}

void ApplicationController::_deviceStatus(const QString& state, const QString& message)
{
    _deviceState = state;
    _status = message;
    if (state != QStringLiteral("Connected")) {
        _device.product.clear();
        _device.firmware.clear();
        _device.build.clear();
    }
    emit changed();
}

void ApplicationController::setDemoConnected(bool connected)
{
    if (!_demo || !_configValid) {
        return;
    }
    if (!connected) {
        _device = {};
        _devices.clear();
        _selected = -1;
        _deviceStatus(QStringLiteral("Disconnected"), tr("DEMO: device disconnected."));
        if (_busy && _collectionState == QStringLiteral("Collecting")) {
            _collector.cancel();
            _collectionState = QStringLiteral("Failed");
            _operation = tr("Device disconnected. Reconnect the same device and retry.");
            emit changed();
        }
        return;
    }
    _device = DeviceInfo::parseVersion(
        QStringLiteral("PRODUCTNAME=SAMO\nPRODUCTBRAND=ACSL\nSDK_VERSION=1.6.2-demo\nBUILDNAME=demo-build\n"));
    _device.serial = QStringLiteral("DEMO-SAMO-001");
    _devices = {
        QVariantMap{{QStringLiteral("serial"), _device.serial}, {QStringLiteral("id"), QStringLiteral("demo")}}};
    _selected = 0;
    _deviceStatus(QStringLiteral("Connected"), tr("DEMO: synthetic SAMO device connected."));
}

void ApplicationController::_recoverUsb()
{
    if (busy() || !_usbRefreshPending) {
        return;
    }
    _usbRefreshPending = false;
    const auto pending = _pendingDevices;
    _pendingDevices.clear();
    _onDevices(pending);
}

void ApplicationController::_onDevices(const QVariantList& devices)
{
    const QString oldId = _selected >= 0 && _selected < _devices.size()
                              ? _devices.at(_selected).toMap().value(QStringLiteral("id")).toString()
                              : QString();
    int preserved = -1;
    for (int i = 0; i < devices.size(); ++i) {
        if (devices.at(i).toMap().value(QStringLiteral("id")).toString() == oldId) {
            preserved = i;
        }
    }
    if (busy()) {
        _pendingDevices = devices;
        _usbRefreshPending = true;
        if (preserved < 0) {
            _deviceStatus(QStringLiteral("Disconnected"),
                          tr("Device disconnected. Reconnect the same camera to retry."));
            if (_collectionState == QStringLiteral("Collecting")) {
                _collector.cancel();
            }
        }
        return;
    }
    _devices = devices;
    _request = 0;
    _adbStage = AdbStage::None;
    _adb.cancel();
    _device = {};
    _selected = preserved;
    if (devices.isEmpty()) {
        _selected = -1;
        _deviceStatus(QStringLiteral("Disconnected"), tr("Waiting for SAMO device..."));
    } else if (preserved >= 0) {
        _resolveDevice(preserved, false);
    } else if (devices.size() == 1) {
        _resolveDevice(0, false);
    } else {
        _selected = -1;
        _deviceStatus(QStringLiteral("UsbDetected"),
                      tr("Multiple SAMO candidates found. Select the camera to continue."));
    }
}

void ApplicationController::selectDevice(int index)
{
    _resolveDevice(index, true);
}

void ApplicationController::_resolveDevice(int index, bool userSelection)
{
    if (busy() || index < 0 || index >= _devices.size() || (userSelection && _page != 0)) {
        return;
    }
    const auto candidate = _devices.at(index).toMap();
    const auto serial = candidate.value(QStringLiteral("serial")).toString();
    if (_page > 0 && !_retrySerial.isEmpty() && serial != _retrySerial) {
        _deviceStatus(QStringLiteral("UnsupportedDevice"),
                      tr("A different camera is connected. Reconnect the original device or return to Connect."));
        return;
    }
    const auto previousSerial = hasArchive() ? _archiveDevice.serial : _device.serial;
    if (_page == 0 && ((!previousSerial.isEmpty() && previousSerial != serial) ||
                       (!_retrySerial.isEmpty() && _retrySerial != serial))) {
        _archivePath.clear();
        _archiveDevice = {};
        _sharingConsent = false;
        _emailState = QStringLiteral("Ready");
        _retrySerial.clear();
        _collectionState = QStringLiteral("Idle");
    }
    _request = 0;
    _adbStage = AdbStage::None;
    _adb.cancel();
    _selected = index;
    _device = {};
    _device.serial = serial;
    _device.usbPath = candidate.value(QStringLiteral("id")).toString();
    if (candidate.value(QStringLiteral("driverMissing")).toBool()) {
        _deviceStatus(QStringLiteral("DriverMissing"), tr("SAMO USB detected. The approved ADB driver is required."));
        return;
    }
    if (_device.serial.isEmpty()) {
        _deviceStatus(
            QStringLiteral("UnsupportedDevice"),
            tr("USB serial mapping is ambiguous. Contact support; no camera will be selected automatically."));
        return;
    }
    _deviceStatus(QStringLiteral("AdbConnecting"), tr("Checking SAMO connection..."));
    _refreshAdb();
}

void ApplicationController::_refreshAdb()
{
    if (_demo || busy() || _adb.busy() || _selected < 0 || _device.serial.isEmpty() ||
        _deviceState == QStringLiteral("DriverMissing")) {
        return;
    }
    _adbStage = AdbStage::Listing;
    _request = _adb.listDevices();
}

void ApplicationController::_onAdb(quint64 id, bool ok, const QByteArray& output, const QString& error)
{
    if (!_request || id != _request) {
        return;
    }
    _request = 0;
    if (!ok) {
        _adbStage = AdbStage::None;
        _deviceStatus(QStringLiteral("Error"), error);
        return;
    }
    if (_adbStage == AdbStage::Listing) {
        QString state;
        bool usb = false;
        for (const auto& line : QString::fromUtf8(output).split(QLatin1Char('\n'))) {
            const auto columns = line.simplified().split(QLatin1Char(' '));
            if (columns.size() >= 2 && columns.first() == _device.serial) {
                state = columns.at(1);
                usb = AdbManager::matchesUsbTransport(line, _device.serial,
#ifdef Q_OS_WIN
                                                      !_device.usbPath.isEmpty()
#else
                                                      false
#endif
                );
                break;
            }
        }
        if (state == QStringLiteral("unauthorized")) {
            _deviceStatus(QStringLiteral("AdbUnauthorized"), tr("Allow USB debugging on the SAMO device, then retry."));
            return;
        }
        if (state == QStringLiteral("offline")) {
            _deviceStatus(QStringLiteral("AdbOffline"), tr("ADB is offline. Reconnect the data cable and retry."));
            return;
        }
        if (state != QStringLiteral("device") || !usb) {
            _deviceStatus(QStringLiteral("AdbConnecting"),
                          tr("Waiting for a matching USB ADB transport. Check the cable and power."));
            return;
        }
        _adbStage = AdbStage::Verifying;
        _deviceStatus(QStringLiteral("VerifyingDevice"), tr("AdbStage::Verifying SAMO identity..."));
        // finished can arrive before QProcess transitions to NotRunning after timeout; defer to event loop.
        QTimer::singleShot(0, this, [this] {
            if (_adbStage == AdbStage::Verifying && !busy()) {
                _request = _adb.verifyDevice(_device.serial);
            }
        });
    } else if (_adbStage == AdbStage::Verifying) {
        auto device = DeviceInfo::parseVersion(QString::fromUtf8(output));
        const auto profile = _config.deviceProfile();
        if (device.product != QStringLiteral("SAMO") ||
            device.brand != profile.value(QStringLiteral("brand")).toString() || device.firmware.isEmpty()) {
            _deviceStatus(QStringLiteral("UnsupportedDevice"),
                          tr("Device identity does not match the approved SAMO profile."));
            return;
        }
        device.serial = _device.serial;
        device.usbPath = _device.usbPath;
        _device = device;
        _deviceStatus(QStringLiteral("Connected"), tr("SAMO connected and verified."));
        _adbStage = AdbStage::None;
    }
}

void ApplicationController::installDriver()
{
    if (busy() || _deviceState != QStringLiteral("DriverMissing")) {
        return;
    }
    _deviceStatus(QStringLiteral("InstallingDriver"), tr("Waiting for Windows driver installation..."));
    _driver.installDriver(_config.driverProfile(), _config.deviceProfile(), _device.usbPath);
    emit changed();
}

void ApplicationController::next()
{
    if (canNext() && _page < 2) {
        ++_page;
        emit changed();
    }
}

void ApplicationController::back()
{
    if (busy()) {
        emit cancellationRequested();
        return;
    }
    if (emailBusy()) {
        return;
    }
    if (_page > 0) {
        --_page;
    }
    emit changed();
}

void ApplicationController::collectLogs()
{
    if (!_configValid || _page != 1 || busy() || _deviceState != QStringLiteral("Connected")) {
        return;
    }
    if (!_retrySerial.isEmpty() && _retrySerial != _device.serial) {
        emit notice(tr("Device changed"),
                    tr("Retry must target the original camera. Return to Connect to start with a different device."));
        return;
    }
    _request = 0;
    _adbStage = AdbStage::None;
    _adb.cancel();
    _archivePath.clear();
    _archiveDevice = {};
    _sharingConsent = false;
    _emailState = QStringLiteral("Ready");
    _busy = true;
    _cancelled = false;
    _collectDevice = _device;
    _retrySerial = _device.serial;
    _collectionState = QStringLiteral("Collecting");
    _completed = 0;
    _total = _config.items().size();
    emit changed();
    _collector.start(_collectDevice, _config, _demo);
}

void ApplicationController::retry()
{
    if (!_configValid) {
        return;
    }
    if (_page == 1) {
        collectLogs();
    } else if (_demo) {
        setDemoConnected(true);
    } else {
        _refreshAdb();
    }
}

void ApplicationController::cancel()
{
    if (!_busy) {
        return;
    }
    _cancelled = true;
    if (_collector.busy()) {
        _collector.cancel();
    } else {
        _archive.cancel();
        _operation = tr("Cancelling archive operation...");
        emit changed();
    }
}

QString ApplicationController::privacyStatement() const
{
    return tr(
        "This app does not collect or analyze user data. Diagnostic logs are collected only at your request "
        "and used solely to investigate and resolve problems encountered during product use. Logs remain "
        "on your computer until you choose to share them with support.");
}

void ApplicationController::setSharingConsent(bool consent)
{
    const bool accepted = consent && _page == 2 && hasArchive();
    if (_sharingConsent != accepted) {
        _sharingConsent = accepted;
        emit changed();
    }
}

void ApplicationController::setCustomerEmail(const QString& email)
{
    if (_customerEmail != email) {
        _customerEmail = email;
        emit changed();
    }
}

void ApplicationController::setIssueDescription(const QString& text)
{
    if (_description != text) {
        _description = text.left(10000);
        emit changed();
    }
}

EmailRequest ApplicationController::_emailRequest() const
{
    return {_config.supportRecipient(), _customerEmail, _description, _archivePath, _archiveDevice};
}

void ApplicationController::createEmailDraft(bool allowOversize)
{
    if (busy() || emailBusy()) {
        return;
    }
    if (!_sharingConsent) {
        emit notice(tr("Consent required"),
                    tr("Please read the log use statement and give your consent before sharing diagnostic logs."));
        return;
    }
    if (_page != 2 || !hasArchive() || !validCustomerEmail()) {
        emit notice(tr("Check support details"),
                    tr("Enter a valid customer email and collect a verified archive first."));
        return;
    }
    if (_demo || !EmailManager::validEmail(_config.supportRecipient())) {
        _emailState = QStringLiteral("ManualRequired");
        emit changed();
        emit notice(tr("Manual delivery"),
                    _demo
                        ? tr("DEMO mode never opens a mail client. Save the sample archive or copy the email content.")
                        : tr("The official support address has not been configured. Save the ZIP and contact your SAMO "
                             "representative."));
        return;
    }
    if (!allowOversize && QFileInfo(_archivePath).size() > _config.warningBytes()) {
        emit attachmentWarning(
            tr("This ZIP exceeds the configured attachment warning size. Your provider may reject it. Save the ZIP for "
               "manual delivery or continue to the draft."));
        return;
    }
    _emailState = QStringLiteral("OpeningDraft");
    _mail.createDraft(_emailRequest());
    emit changed();
}

void ApplicationController::copyEmailContent()
{
    if (!hasArchive()) {
        return;
    }
    const auto request = _emailRequest();
    QGuiApplication::clipboard()->setText(
        QStringLiteral("To: %1\nSubject: %2\n\n%3")
            .arg(request.recipient, EmailManager::subject(request), EmailManager::body(request)));
    emit notice(tr("Email content copied"), tr("Paste into your mail client or webmail and attach the ZIP manually. "
                                               "Customer Email does not change your mail client's sender account."));
}

void ApplicationController::openLogFolder()
{
    if (!QDir().mkpath(_outputDirectory) ||
        !QDesktopServices::openUrl(
            QUrl::fromLocalFile(hasArchive() ? QFileInfo(_archivePath).absolutePath() : _outputDirectory))) {
        emit notice(tr("Open folder"), tr("Could not open the folder. Local path: %1").arg(_outputDirectory));
    }
}

void ApplicationController::saveAs()
{
    if (busy() || !hasArchive()) {
        return;
    }
    const auto destination =
        QFileDialog::getSaveFileName(nullptr, tr("Save diagnostic archive"), _archivePath, tr("ZIP archive (*.zip)"));
    if (destination.isEmpty() ||
        QFileInfo(destination).absoluteFilePath() == QFileInfo(_archivePath).absoluteFilePath()) {
        return;
    }
    _busy = true;
    _exporting = true;
    _cancelled = false;
    _archive.copyArchive(_archivePath, destination);
    emit changed();
}

void ApplicationController::finish()
{
    if (busy()) {
        emit cancellationRequested();
    } else if (!emailBusy()) {
        emit closeRequested();
    }
}

void ApplicationController::troubleshoot()
{
    emit notice(
        tr("Connection troubleshooting"),
        tr("Use a USB data cable and power on SAMO. Connect to the vertical USB port on the left-rear of the upper "
           "housing.\n\nMissing driver: install the official signed SAMO package when prompted.\nUnauthorized: allow "
           "the device's USB debugging prompt.\nOffline: reconnect and retry.\nUnsupported or ambiguous device: check "
           "the approved USB profile and serial mapping with support.\n\nCurrent status: %1")
            .arg(_status));
}
