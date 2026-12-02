#include <cstdio>
#include <zip.h>

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>
#include <QtCore/QTemporaryDir>
#include <QtTest/QSignalSpy>
#include <QtTest/QtTest>

#include "archive/ArchiveManager.h"
#include "core/ApplicationController.h"
#include "core/ConfigManager.h"
#include "email/EmailManager.h"
#include "ui/WindowGeometry.h"

class SamoTest : public QObject
{
    Q_OBJECT
private slots:

    void safePaths()
    {
        QVERIFY(ConfigManager::safeRelativePath(QStringLiteral("device/version")));
        for (const auto& p :
             {QStringLiteral("../secret"), QStringLiteral("/etc/passwd"), QStringLiteral("C:/a"),
              QStringLiteral("a/../b"), QStringLiteral("a\\b"), QStringLiteral(""), QStringLiteral("a:stream"),
              QStringLiteral("CON"), QStringLiteral("a/COM1.txt"), QStringLiteral("a/trailing.")}) {
            QVERIFY2(!ConfigManager::safeRelativePath(p), qPrintable(p));
        }
    }

    void identity()
    {
        auto info = DeviceInfo::parseVersion(
            QStringLiteral("PRODUCTNAME=SAMO\nPRODUCTBRAND=ACSL\nBUILDNAME=build-12\nSDK_VERSION=1.6.2\n"));
        QCOMPARE(info.product, QStringLiteral("SAMO"));
        QCOMPARE(info.firmware, QStringLiteral("1.6.2"));
        QCOMPARE(info.build, QStringLiteral("build-12"));
        QVERIFY(DeviceInfo::parseVersion(QStringLiteral("PRODUCTNAME=OTHER\n")).product != QStringLiteral("SAMO"));
    }

    void configFailClosed()
    {
        ConfigManager config;
        QVERIFY(config.load(QStringLiteral(SAMO_SOURCE_DIR "/config")));
        QVERIFY(!config.productionReady());
        QVERIFY(config.connectionEnabled());
        QVERIFY(config.logsApproved());
        QVERIFY(config.supportRecipient().isEmpty());
        QVERIFY(!ConfigManager::allowedCommand({QStringLiteral("reboot")}));
        QVERIFY(!ConfigManager::allowedCommand({QStringLiteral("dmesg; reboot")}));
        QVERIFY(ConfigManager::allowedCommand({QStringLiteral("systemctl"), QStringLiteral("--failed")}));
    }

    void usbConnectionIds();
    void realAdbConnectionWorkflow();
    void realConnectionStates_data();
    void realConnectionStates();
    void connectionPidValidation_data();
    void connectionPidValidation();
    void adbTransportAndCancellation();
    void switchingDeviceClearsRetry();
    void archiveExport();
    void deferredUsbRecovery();
    void reservedMetadataPaths();
    void invalidConfigurationCannotRetry();
    void windowsUsbCorrelation();
    void collectionOutcomes();
    void cameraDirectoryArchive();
    void demoDisconnectRetry();
    void archiveRoundTrip();
    void archiveRejectsSymlinks();
    void demoWorkflow();

    void windowFrameFitsWorkArea()
    {
        const QMargins nativeFrame(8, 31, 8, 8);
        const QSize minimum(720, 560);
        const QList<QRect> desktops = {QRect(0, 0, 1920, 1040), QRect(48, 0, 1872, 1080), QRect(-1280, 24, 1280, 696),
                                       QRect(0, 0, 640, 440)};
        for (const auto& available : desktops) {
            const auto result =
                WindowGeometry::constrainFrame(available, QRect(-2000, -100, 2400, 1800), minimum, nativeFrame);
            QVERIFY(available.contains(result));
            QVERIFY(result.width() > nativeFrame.left() + nativeFrame.right());
            QVERIFY(result.height() > nativeFrame.top() + nativeFrame.bottom());
            QCOMPARE(WindowGeometry::constrainFrame(available, result, minimum, nativeFrame), result);
        }
        const QRect normal(180, 120, 900, 700);
        QCOMPARE(WindowGeometry::constrainFrame(desktops.first(), normal, minimum, nativeFrame), normal);
    }

    void generatedToolVersion()
    {
        const auto version = QStringLiteral(SAMO_VERSION);
        QVERIFY(QRegularExpression(QStringLiteral("^[0-9]+\\.[0-9]+\\.[0-9]+$")).match(version).hasMatch());
        EmailRequest request;
        QVERIFY(EmailManager::body(request).contains(QStringLiteral("Customer Tools Version: ") + version));
    }

    void emailValidation()
    {
        QVERIFY(EmailManager::validEmail(QStringLiteral("person+tag@example.com")));
        QVERIFY(!EmailManager::validEmail(QStringLiteral("bad\n@example.com")));
        QVERIFY(!EmailManager::validEmail(QStringLiteral("no-at")));
    }
};

void SamoTest::usbConnectionIds()
{
    ConfigManager config;
    QVERIFY(config.load(QStringLiteral(SAMO_SOURCE_DIR "/config")));
    const auto profile = config.deviceProfile();
    QVERIFY(UsbManager::matchesDevice(0x05C6, 0x901D, profile));
    QVERIFY(UsbManager::matchesDevice(0x05C6, 0x901E, profile));
    QVERIFY(!UsbManager::matchesDevice(0x05C7, 0x901D, profile));
    QVERIFY(!UsbManager::matchesDevice(0x05C6, 0x901F, profile));
}

void SamoTest::realAdbConnectionWorkflow()
{
    QTemporaryDir output;
    const auto previous = qgetenv("SAMO_TEST_ADB_CALLS");
    const auto restoreEnvironment = qScopeGuard([previous] {
        if (previous.isNull()) {
            qunsetenv("SAMO_TEST_ADB_CALLS");
        } else {
            qputenv("SAMO_TEST_ADB_CALLS", previous);
        }
    });
    const auto calls = output.filePath(QStringLiteral("adb-calls.txt"));
    qputenv("SAMO_TEST_ADB_CALLS", calls.toUtf8());
    ApplicationController controller(false, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    controller._adb._executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                                  + QStringLiteral(".exe")
#endif
        ;
    const QVariantMap candidate{{QStringLiteral("id"), QStringLiteral("USB:1:2")},
                                {QStringLiteral("vid"), 0x05C6},
                                {QStringLiteral("pid"), 0x901E}};
    controller._onDevices({candidate});
    QTRY_COMPARE(controller.deviceState(), QStringLiteral("Connected"));
    QVERIFY(controller.canNext());
    QVERIFY(!controller.demo());
    QVERIFY(controller.firmware().isEmpty());
    QCOMPARE(controller.serial(), QStringLiteral("REAL001"));
    QFile log(calls);
    QVERIFY(log.open(QIODevice::ReadOnly));
    QCOMPARE(log.readAll(), QByteArray("devices -l\n"));
    controller._onDevices({});
    QCOMPARE(controller.deviceState(), QStringLiteral("Disconnected"));
    QVERIFY(!controller.canNext());
    auto other = candidate;
    other.insert(QStringLiteral("id"), QStringLiteral("USB:1:3"));
    other.insert(QStringLiteral("serial"), QStringLiteral("OTHER001"));
    controller._onDevices({candidate, other});
    QCOMPARE(controller.deviceState(), QStringLiteral("UsbDetected"));
    QCOMPARE(controller.selectedIndex(), -1);
    QVERIFY(!controller.canNext());
    controller.selectDevice(0);
    QTRY_COMPARE(controller.deviceState(), QStringLiteral("Connected"));
    controller._onDevices({});
    controller._onAdb(999, true, QByteArray("REAL001 device usb:1-2\n"), {});
    QCOMPARE(controller.deviceState(), QStringLiteral("Disconnected"));
}

void SamoTest::realConnectionStates_data()
{
    QTest::addColumn<QByteArray>("listing");
    QTest::addColumn<QString>("expectedState");
    QTest::newRow("online USB") << QByteArray("List of devices attached\r\nREAL001 device usb:1-2 product:SAMO\r\n")
                                << QStringLiteral("Connected");
    QTest::newRow("plain online entry") << QByteArray("TEST375cc0000000000 device\n") << QStringLiteral("Connected");
    QTest::newRow("reported device")
        << QByteArray(
               "TEST375cc0000000000 device usb:1-2.1 product:qrb5165-qti-distro-ubuntu-fullstack-perf transport_id:1\n")
        << QStringLiteral("Connected");
    QTest::newRow("duplicate ADB serial")
        << QByteArray("REAL001 device usb:1-2\nREAL001 device usb:1-3\n") << QStringLiteral("UsbDetected");
    QTest::newRow("unauthorized") << QByteArray("REAL001 unauthorized usb:1-2\n") << QStringLiteral("AdbUnauthorized");
    QTest::newRow("offline") << QByteArray("REAL001 offline usb:1-2\n") << QStringLiteral("AdbOffline");
    QTest::newRow("not listed") << QByteArray("List of devices attached\n") << QStringLiteral("AdbConnecting");
    QTest::newRow("different serial") << QByteArray("OTHER001 device usb:1-2\n") << QStringLiteral("Connected");
    QTest::newRow("network only") << QByteArray("192.168.1.2:5555 device product:SAMO\n")
                                  << QStringLiteral("AdbConnecting");
}

void SamoTest::realConnectionStates()
{
    QFETCH(QByteArray, listing);
    QFETCH(QString, expectedState);
    QTemporaryDir output;
    ApplicationController controller(false, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    controller._device.serial = QStringLiteral("REAL001");
    controller._device.usbPath = QStringLiteral("USB\\VID_05C6&PID_901E\\REAL001");
    controller._devices = {QVariantMap{{QStringLiteral("id"), controller._device.usbPath},
                                       {QStringLiteral("serial"), controller._device.serial}}};
    controller._selected = 0;
    controller._request = 17;
    controller._adbStage = ApplicationController::AdbStage::Listing;
    controller._onAdb(16, true, listing, {});
    QCOMPARE(controller._request, quint64(17));
    controller._onAdb(17, true, listing, {});
    QCOMPARE(controller.deviceState(), expectedState);
    QCOMPARE(controller.canNext(), expectedState == QStringLiteral("Connected"));
    QVERIFY(controller.firmware().isEmpty());
    if (expectedState == QStringLiteral("Connected")) {
        QCOMPARE(controller._device.product, QStringLiteral("SAMO"));
    }
}

void SamoTest::connectionPidValidation_data()
{
    QTest::addColumn<QJsonValue>("pids");
    QTest::addColumn<bool>("valid");
    QTest::newRow("both modes") << QJsonValue(QJsonArray{QStringLiteral("0x901D"), QStringLiteral("0x901E")}) << true;
    QTest::newRow("empty") << QJsonValue(QJsonArray{}) << false;
    QTest::newRow("duplicate") << QJsonValue(QJsonArray{QStringLiteral("0x901D"), QStringLiteral("0x901D")}) << false;
    QTest::newRow("malformed") << QJsonValue(QJsonArray{QStringLiteral("0x901D"), QStringLiteral("901E")}) << false;
    QTest::newRow("wrong type") << QJsonValue(QStringLiteral("0x901D")) << false;
}

void SamoTest::connectionPidValidation()
{
    QFETCH(QJsonValue, pids);
    QFETCH(bool, valid);
    QTemporaryDir directory;
    for (const auto& name : {QStringLiteral("logs.json"), QStringLiteral("support.json")}) {
        QVERIFY(QFile::copy(QStringLiteral(SAMO_SOURCE_DIR "/config/") + name, directory.filePath(name)));
    }
    QFile source(QStringLiteral(SAMO_SOURCE_DIR "/config/devices.json"));
    QVERIFY(source.open(QIODevice::ReadOnly));
    auto object = QJsonDocument::fromJson(source.readAll()).object();
    auto profiles = object.value(QStringLiteral("devices")).toArray();
    auto profile = profiles.first().toObject();
    profile.insert(QStringLiteral("pids"), pids);
    profiles.replace(0, profile);
    object.insert(QStringLiteral("devices"), profiles);
    QFile target(directory.filePath(QStringLiteral("devices.json")));
    QVERIFY(target.open(QIODevice::WriteOnly));
    target.write(QJsonDocument(object).toJson());
    target.close();
    ConfigManager config;
    QCOMPARE(config.load(directory.path()), valid);
}

void SamoTest::adbTransportAndCancellation()
{
    const auto executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                            + QStringLiteral(".exe")
#endif
        ;
    AdbManager adb(nullptr, executable);
    QSignalSpy spy(&adb, &AdbManager::finished);
    QVERIFY(adb.listDevices());
    QTRY_COMPARE(spy.size(), 1);
    QVERIFY(spy.at(0).at(1).toBool());
    QCOMPARE(AdbManager::usbSerials(spy.at(0).at(2).toByteArray()), QStringList{QStringLiteral("REAL001")});
    QVERIFY(adb.verifyDevice(QStringLiteral("REAL001")));
    QTRY_COMPARE(spy.size(), 2);
    QCOMPARE(DeviceInfo::parseVersion(QString::fromUtf8(spy.at(1).at(2).toByteArray())).product,
             QStringLiteral("SAMO"));
    QVERIFY(!adb.executeShell(QStringLiteral("REAL001"), {QStringLiteral("reboot")}, 100));
    QVERIFY(adb.executeShell(QStringLiteral("REAL001"), {QStringLiteral("dmesg")}, 80));
    QTRY_COMPARE(spy.size(), 3);
    QVERIFY(!spy.at(2).at(1).toBool());
    QVERIFY(!adb.busy());
    // Completion must mean the process is stopped so an immediate retry is possible.
    QVERIFY(adb.executeShell(QStringLiteral("REAL001"), {QStringLiteral("dmesg")}, 10000));
    adb.cancel();
    QTRY_COMPARE(spy.size(), 4);
    QVERIFY(!spy.at(3).at(1).toBool());
    QVERIFY(adb.listDevices());
    QTRY_COMPARE(spy.size(), 5);
    QVERIFY(spy.at(4).at(1).toBool());
}

void SamoTest::switchingDeviceClearsRetry()
{
    QTemporaryDir output;
    ApplicationController controller(false, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    controller._adb._executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                                  + QStringLiteral(".exe")
#endif
        ;
    controller._retrySerial = QStringLiteral("DEVICE-A");
    controller._collectionState = QStringLiteral("Failed");
    controller._onDevices({QVariantMap{{QStringLiteral("id"), QStringLiteral("USB:1:2")}}});
    QVERIFY(!controller._retrySerial.isEmpty());
    QTRY_COMPARE(controller.deviceState(), QStringLiteral("Connected"));
    QVERIFY(controller._retrySerial.isEmpty());
    QCOMPARE(controller.serial(), QStringLiteral("REAL001"));
}

void SamoTest::archiveExport()
{
    QTemporaryDir root;
    QDir().mkpath(root.filePath(QStringLiteral("workspace")));
    QFile data(root.filePath(QStringLiteral("workspace/diagnostic.txt")));
    QVERIFY(data.open(QIODevice::WriteOnly));
    data.write("diagnostic");
    data.close();
    ArchiveManager manager;
    QSignalSpy spy(&manager, &ArchiveManager::finished);
    manager.createArchive(root.filePath(QStringLiteral("workspace")), root.filePath(QStringLiteral("source.zip")));
    QTRY_COMPARE(spy.size(), 1);
    QVERIFY(spy.at(0).at(0).toBool());
    manager.copyArchive(root.filePath(QStringLiteral("source.zip")), root.filePath(QStringLiteral("export.zip")));
    QTRY_COMPARE(spy.size(), 2);
    QVERIFY(spy.at(1).at(0).toBool());
    QVERIFY(ArchiveManager::verifyArchive(root.filePath(QStringLiteral("export.zip"))));
    manager.copyArchive(root.filePath(QStringLiteral("missing.zip")), root.filePath(QStringLiteral("export.zip")));
    QTRY_COMPARE(spy.size(), 3);
    QVERIFY(!spy.at(2).at(0).toBool());
    QVERIFY(ArchiveManager::verifyArchive(root.filePath(QStringLiteral("export.zip"))));
}

void SamoTest::deferredUsbRecovery()
{
    QTemporaryDir output;
    ApplicationController controller(false, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    controller._adb._executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                                  + QStringLiteral(".exe")
#endif
        ;
    controller._onDevices({QVariantMap{{QStringLiteral("id"), QStringLiteral("USB:1:2")}}});
    QTRY_COMPARE(controller.deviceState(), QStringLiteral("Connected"));
    const auto candidates = controller.devices();
    controller._busy = true;
    controller._collectionState = QStringLiteral("Archiving");
    controller._onDevices({});
    controller._onDevices(candidates);
    controller._busy = false;
    controller._recoverUsb();
    QVERIFY(!controller._usbRefreshPending);
    QTRY_COMPARE(controller.deviceState(), QStringLiteral("Connected"));
    QCOMPARE(controller.serial(), QStringLiteral("REAL001"));
}

void SamoTest::reservedMetadataPaths()
{
    QTemporaryDir directory;
    for (const auto& name : {QStringLiteral("devices.json"), QStringLiteral("support.json")}) {
        QVERIFY(QFile::copy(QStringLiteral(SAMO_SOURCE_DIR "/config/") + name, directory.filePath(name)));
    }
    QFile source(QStringLiteral(SAMO_SOURCE_DIR "/config/logs.json"));
    QVERIFY(source.open(QIODevice::ReadOnly));
    const auto original = QJsonDocument::fromJson(source.readAll()).object();
    for (const auto& path : {QStringLiteral("MANIFEST.JSON"), QStringLiteral("Tool/collection.log"),
                             QStringLiteral("tool"), QStringLiteral("manifest.json/entry")}) {
        auto object = original;
        auto items = object.value(QStringLiteral("items")).toArray();
        auto item = items.first().toObject();
        item.insert(QStringLiteral("local"), path);
        items.replace(0, item);
        object.insert(QStringLiteral("items"), items);
        QFile target(directory.filePath(QStringLiteral("logs.json")));
        QVERIFY(target.open(QIODevice::WriteOnly));
        target.write(QJsonDocument(object).toJson());
        target.close();
        ConfigManager config;
        QVERIFY2(!config.load(directory.path()), qPrintable(path));
        QVERIFY(config.items().isEmpty());
        QVERIFY(!config.isValid());
    }
}

void SamoTest::invalidConfigurationCannotRetry()
{
    QTemporaryDir directory;
    ApplicationController controller(true, directory.path(), directory.path());
    controller.start();
    QCOMPARE(controller.deviceState(), QStringLiteral("Error"));
    controller.retry();
    controller.setDemoConnected(true);
    controller.next();
    controller.collectLogs();
    QVERIFY(!controller.canNext());
    QCOMPARE(controller.page(), 0);
    QVERIFY(!controller.busy());
}

void SamoTest::windowsUsbCorrelation()
{
    QVERIFY(AdbManager::matchesUsbTransport(QStringLiteral("REAL001 device product:SAMO transport_id:1"),
                                            QStringLiteral("REAL001"), true));
    QVERIFY(!AdbManager::matchesUsbTransport(QStringLiteral("REAL001 device product:SAMO transport_id:1"),
                                             QStringLiteral("REAL001"), false));
    QVERIFY(!AdbManager::matchesUsbTransport(QStringLiteral("192.168.1.2:5555 device product:SAMO"),
                                             QStringLiteral("192.168.1.2:5555"), true));
    QVERIFY(!AdbManager::matchesUsbTransport(QStringLiteral("emulator-5554 device product:SAMO"),
                                             QStringLiteral("emulator-5554"), true));
    QVERIFY(AdbManager::matchesUsbTransport(QStringLiteral("REAL001 device usb:1-2 product:SAMO"),
                                            QStringLiteral("REAL001"), false));
}

void SamoTest::collectionOutcomes()
{
    QTemporaryDir configDir;
    for (const auto& name : {QStringLiteral("devices.json"), QStringLiteral("support.json")}) {
        QVERIFY(QFile::copy(QStringLiteral(SAMO_SOURCE_DIR "/config/") + name, configDir.filePath(name)));
    }
    QFile profile(QStringLiteral(SAMO_SOURCE_DIR "/config/logs.json"));
    QVERIFY(profile.open(QIODevice::ReadOnly));
    auto json = QJsonDocument::fromJson(profile.readAll()).object();
    json.insert(QStringLiteral("approved"), true);
    auto items = json.value(QStringLiteral("items")).toArray();
    items.append(QJsonObject{{QStringLiteral("id"), QStringLiteral("kernel")},
                             {QStringLiteral("type"), QStringLiteral("shell")},
                             {QStringLiteral("args"), QJsonArray{QStringLiteral("dmesg")}},
                             {QStringLiteral("local"), QStringLiteral("system/dmesg.txt")},
                             {QStringLiteral("required"), false}});
    json.insert(QStringLiteral("items"), items);
    QFile logs(configDir.filePath(QStringLiteral("logs.json")));
    QVERIFY(logs.open(QIODevice::WriteOnly));
    logs.write(QJsonDocument(json).toJson());
    logs.close();
    ConfigManager config;
    QVERIFY(config.load(configDir.path()));
    const auto executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                            + QStringLiteral(".exe")
#endif
        ;
    LogCollector collector(nullptr, executable);
    QSignalSpy spy(&collector, &LogCollector::finished);
    DeviceInfo device;
    device.serial = QStringLiteral("COLLECT");
    device.product = QStringLiteral("SAMO");
    collector.start(device, config, false);
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 10000);
    QVERIFY(spy.at(0).at(0).toBool());
    QVERIFY(spy.at(0).at(1).toBool());
    QFile manifest(QDir(collector.workspace()).filePath(QStringLiteral("manifest.json")));
    QVERIFY(manifest.open(QIODevice::ReadOnly));
    const auto document = QJsonDocument::fromJson(manifest.readAll()).object();
    manifest.close();
    QCOMPARE(document.value(QStringLiteral("serial")).toString(), device.serial);
    QCOMPARE(document.value(QStringLiteral("completionStatus")).toString(), QStringLiteral("CompletedWithWarnings"));
    QCOMPARE(document.value(QStringLiteral("items")).toArray().size(), config.items().size());
    QVERIFY(!document.value(QStringLiteral("demo")).toBool());
    device.serial = QStringLiteral("REQUIRED-FAIL");
    collector.start(device, config, false);
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 2, 10000);
    QVERIFY(!spy.at(1).at(0).toBool());
    QVERIFY(collector.workspace().isEmpty());
}

void SamoTest::cameraDirectoryArchive()
{
    QTemporaryDir root;
    for (const auto& name : {QStringLiteral("devices.json"), QStringLiteral("support.json")}) {
        QVERIFY(QFile::copy(QStringLiteral(SAMO_SOURCE_DIR "/config/") + name, root.filePath(name)));
    }
    QFile source(QStringLiteral(SAMO_SOURCE_DIR "/config/logs.json"));
    QVERIFY(source.open(QIODevice::ReadOnly));
    auto profile = QJsonDocument::fromJson(source.readAll()).object();
    QVERIFY(profile.value(QStringLiteral("approved")).toBool());
    const auto configuredItems = profile.value(QStringLiteral("items")).toArray();
    QCOMPARE(configuredItems.size(), 3);
    QCOMPARE(configuredItems.at(0).toObject().value(QStringLiteral("remote")).toString(),
             QStringLiteral("/etc/aerora-version"));
    QCOMPARE(configuredItems.at(1).toObject().value(QStringLiteral("remote")).toString(),
             QStringLiteral("/etc/gimbal-version"));
    QCOMPARE(configuredItems.at(2).toObject().value(QStringLiteral("remote")).toString(),
             QStringLiteral("/data/camera"));
    QVERIFY(ConfigManager::allowedPullPath(QStringLiteral("/etc/gimbal-version")));
    bool cameraFound = false;
    for (const auto& value : profile.value(QStringLiteral("items")).toArray()) {
        const auto item = value.toObject();
        if (item.value(QStringLiteral("id")).toString() == QStringLiteral("camera")) {
            QCOMPARE(item.value(QStringLiteral("remote")).toString(), QStringLiteral("/data/camera"));
            cameraFound = true;
        }
        QVERIFY(item.value(QStringLiteral("id")).toString() != QStringLiteral("usb"));
    }
    QVERIFY(cameraFound);
    profile.insert(QStringLiteral("approved"), true);
    QFile target(root.filePath(QStringLiteral("logs.json")));
    QVERIFY(target.open(QIODevice::WriteOnly));
    target.write(QJsonDocument(profile).toJson());
    target.close();
    ConfigManager config;
    QVERIFY(config.load(root.path()));
    const auto executable = QCoreApplication::applicationDirPath() + QStringLiteral("/samo-fake-adb")
#ifdef Q_OS_WIN
                            + QStringLiteral(".exe")
#endif
        ;
    LogCollector collector(nullptr, executable);
    QSignalSpy collected(&collector, &LogCollector::finished);
    DeviceInfo device;
    device.serial = QStringLiteral("COLLECT");
    device.product = QStringLiteral("SAMO");
    collector.start(device, config, false);
    QTRY_COMPARE_WITH_TIMEOUT(collected.size(), 1, 10000);
    QVERIFY2(collected.at(0).at(0).toBool(), qPrintable(collected.at(0).at(2).toString()));
    const QStringList cameraFiles = {QStringLiteral("camera/usb_disconnect.log"),
                                     QStringLiteral("camera/log/nested/session log.txt"),
                                     QStringLiteral("camera/.hidden-log"), QStringLiteral("camera/.hidden/nested.log")};
    const auto files =
        cameraFiles + QStringList{QStringLiteral("device/aerora-version"), QStringLiteral("device/gimbal-version")};
    QVERIFY(!collected.at(0).at(1).toBool());
    for (const auto& name : files) {
        QVERIFY2(QFileInfo::exists(QDir(collector.workspace()).filePath(name)), qPrintable(name));
    }
    QVERIFY(!QFileInfo::exists(QDir(collector.workspace()).filePath(QStringLiteral("camera/camera"))));
    QFile manifest(QDir(collector.workspace()).filePath(QStringLiteral("manifest.json")));
    QVERIFY(manifest.open(QIODevice::ReadOnly));
    const auto entries = QJsonDocument::fromJson(manifest.readAll()).object().value(QStringLiteral("items")).toArray();
    manifest.close();
    for (const auto& value : entries) {
        const auto entry = value.toObject();
        if (entry.value(QStringLiteral("id")).toString() == QStringLiteral("camera")) {
            QCOMPARE(entry.value(QStringLiteral("size")).toInteger(), qint64(cameraFiles.size() * 17));
        }
    }
    ArchiveManager archive;
    QSignalSpy archived(&archive, &ArchiveManager::finished);
    const auto destination = root.filePath(QStringLiteral("camera.zip"));
    archive.createArchive(collector.workspace(), destination);
    QTRY_COMPARE_WITH_TIMEOUT(archived.size(), 1, 10000);
    QVERIFY(archived.at(0).at(0).toBool());
    int error = 0;
    auto zip = zip_open(destination.toUtf8().constData(), ZIP_RDONLY, &error);
    QVERIFY(zip);
    bool contentsMatch = zip_name_locate(zip, "camera/empty-subdir/", 0) >= 0;
    for (const auto& name : files) {
        auto entry = zip_fopen(zip, name.toUtf8().constData(), 0);
        if (!entry) {
            contentsMatch = false;
            continue;
        }
        char bytes[64]{};
        const auto count = zip_fread(entry, bytes, sizeof(bytes));
        contentsMatch =
            contentsMatch && count == 17 && QByteArray(bytes, int(count)) == QByteArray("test diagnostics\n");
        zip_fclose(entry);
    }
    zip_close(zip);
    QVERIFY(contentsMatch);
    QVERIFY(!ConfigManager::allowedPullPath(QStringLiteral("/data")));
    QVERIFY(!ConfigManager::allowedPullPath(QStringLiteral("/data/camera/../private")));
    AdbManager adb(nullptr, executable);
    QVERIFY(!adb.pull(device.serial, QStringLiteral("/data"), root.filePath(QStringLiteral("outside")), 1000));
}

void SamoTest::demoDisconnectRetry()
{
    QTemporaryDir output;
    ApplicationController controller(true, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    controller.start();
    QTRY_VERIFY(controller.canNext());
    controller.next();
    controller.collectLogs();
    controller.setDemoConnected(false);
    QTRY_VERIFY(!controller.busy());
    QCOMPARE(controller.collectionState(), QStringLiteral("Failed"));
    QVERIFY(!controller.canNext());
    controller.setDemoConnected(true);
    controller.retry();
    QTRY_VERIFY_WITH_TIMEOUT(controller.canNext(), 10000);
    const auto firstArchive = controller.archivePath();
    controller.setDemoConnected(false);
    QVERIFY(controller.canNext());
    QCOMPARE(controller.serial(), QStringLiteral("DEMO-SAMO-001"));
    controller.next();
    QCOMPARE(controller.page(), 2);
    controller.back();
    controller.setDemoConnected(true);
    controller.collectLogs();
    QVERIFY(!controller.hasArchive());
    QTRY_VERIFY_WITH_TIMEOUT(controller.canNext(), 10000);
    QVERIFY(controller.archivePath() != firstArchive);
    QVERIFY(QFile::exists(firstArchive));
}

void SamoTest::archiveRoundTrip()
{
    QTemporaryDir root;
    QDir().mkpath(root.filePath(QStringLiteral("workspace/device")));
    QFile file(root.filePath(QStringLiteral("workspace/device/\u7248\u672c.txt")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("diagnostics");
    file.close();
    ArchiveManager manager;
    QSignalSpy spy(&manager, &ArchiveManager::finished);
    manager.createArchive(root.filePath(QStringLiteral("workspace")),
                          root.filePath(QStringLiteral("\u65e5\u5fd7.zip")));
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 10000);
    QVERIFY2(spy.at(0).at(0).toBool(), qPrintable(spy.at(0).at(2).toString()));
    QVERIFY(ArchiveManager::verifyArchive(root.filePath(QStringLiteral("\u65e5\u5fd7.zip"))));
    QVERIFY(QDir(root.path())
                .entryList({QStringLiteral(".samo-*")}, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)
                .isEmpty());
    manager.createArchive(root.filePath(QStringLiteral("workspace")),
                          root.filePath(QStringLiteral("\u65e5\u5fd7.zip")));
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 2, 10000);
    QVERIFY(!spy.at(1).at(0).toBool());  // Never replace an existing archive.
    QFile corrupt(root.filePath(QStringLiteral("broken.zip")));
    QVERIFY(corrupt.open(QIODevice::WriteOnly));
    corrupt.write("broken");
    corrupt.close();
    QVERIFY(!ArchiveManager::verifyArchive(corrupt.fileName()));
}

void SamoTest::archiveRejectsSymlinks()
{
#ifndef Q_OS_WIN
    QTemporaryDir root;
    QDir().mkpath(root.filePath(QStringLiteral("workspace")));
    QVERIFY(QFile::link(QStringLiteral("/etc/passwd"), root.filePath(QStringLiteral("workspace/link"))));
    ArchiveManager manager;
    QSignalSpy spy(&manager, &ArchiveManager::finished);
    manager.createArchive(root.filePath(QStringLiteral("workspace")), root.filePath(QStringLiteral("unsafe.zip")));
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 10000);
    QVERIFY(!spy.at(0).at(0).toBool());
#endif
}

void SamoTest::demoWorkflow()
{
    QTemporaryDir output;
    ApplicationController controller(true, QStringLiteral(SAMO_SOURCE_DIR "/config"), output.path());
    QCOMPARE(controller.page(), 0);
    QVERIFY(!controller.canNext());
    controller.next();
    QCOMPARE(controller.page(), 0);
    controller.start();
    QTRY_VERIFY(controller.canNext());
    controller.next();
    QCOMPARE(controller.page(), 1);
    QVERIFY(!controller.canNext());
    controller.collectLogs();
    QTRY_VERIFY_WITH_TIMEOUT(controller.canNext(), 10000);
    QVERIFY(QFile::exists(controller.archivePath()));
    controller.next();
    QCOMPARE(controller.page(), 2);
    controller.setDemoConnected(false);
    QVERIFY(QFile::exists(controller.archivePath()));
    controller.setCustomerEmail(QStringLiteral("test@example.com"));
    QSignalSpy notices(&controller, &ApplicationController::notice);
    controller.createEmailDraft();
    QCOMPARE(controller.emailState(), QStringLiteral("Ready"));
    QCOMPARE(notices.size(), 1);
    QVERIFY(notices.at(0).at(1).toString().contains(QStringLiteral("consent"), Qt::CaseInsensitive));
    QVERIFY(!controller.sharingConsent());
    controller.setSharingConsent(true);
    QVERIFY(controller.sharingConsent());
    controller.createEmailDraft();
    QCOMPARE(controller.emailState(), QStringLiteral("ManualRequired"));
    controller.setSharingConsent(false);
    notices.clear();
    controller.createEmailDraft(true);
    QCOMPARE(notices.size(), 1);
    QVERIFY(notices.at(0).at(1).toString().contains(QStringLiteral("consent"), Qt::CaseInsensitive));
    controller.setSharingConsent(true);

    controller.back();
    controller.back();
    controller.setDemoConnected(true);
    QTRY_VERIFY(controller.canNext());
    controller.next();
    controller.collectLogs();
    QVERIFY(!controller.sharingConsent());
    controller.cancel();
    QVERIFY(!controller.busy());
    QCOMPARE(controller.collectionState(), QStringLiteral("Cancelled"));
    QTest::qWait(150);
    QVERIFY(!controller.canNext());
}

int main(int argc, char** argv)
{
    // CTest must retain the last entered test even if Windows terminates a hung process.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    QCoreApplication app(argc, argv);
    SamoTest tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "tst_samo.moc"
