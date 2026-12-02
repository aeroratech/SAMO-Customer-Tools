#pragma once
#include <QtCore/QObject>
#include <QtCore/QVariantList>

#include "ConfigManager.h"
#include "DeviceInfo.h"
#include "adb/AdbManager.h"
#include "archive/ArchiveManager.h"
#include "driver/DriverManager.h"
#include "email/EmailManager.h"
#include "logs/LogCollector.h"
#include "usb/UsbManager.h"

/// Owns workflow state and keeps completed archives bound to their original device.
class ApplicationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int page READ page NOTIFY changed)
    Q_PROPERTY(bool demo READ demo CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool canNext READ canNext NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString deviceState READ deviceState NOTIFY changed)
    Q_PROPERTY(QString collectionState READ collectionState NOTIFY changed)
    Q_PROPERTY(QString emailState READ emailState NOTIFY changed)
    Q_PROPERTY(QString serial READ serial NOTIFY changed)
    Q_PROPERTY(QString firmware READ firmware NOTIFY changed)
    Q_PROPERTY(QString buildName READ buildName NOTIFY changed)
    Q_PROPERTY(QString archivePath READ archivePath NOTIFY changed)
    Q_PROPERTY(QString archiveName READ archiveName NOTIFY changed)
    Q_PROPERTY(QString archiveSize READ archiveSize NOTIFY changed)
    Q_PROPERTY(bool hasArchive READ hasArchive NOTIFY changed)
    Q_PROPERTY(int completedTasks READ completedTasks NOTIFY changed)
    Q_PROPERTY(int totalTasks READ totalTasks NOTIFY changed)
    Q_PROPERTY(QString operation READ operation NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(int selectedIndex READ selectedIndex NOTIFY changed)
    Q_PROPERTY(QString customerEmail READ customerEmail WRITE setCustomerEmail NOTIFY changed)
    Q_PROPERTY(QString issueDescription READ issueDescription WRITE setIssueDescription NOTIFY changed)
    Q_PROPERTY(bool validCustomerEmail READ validCustomerEmail NOTIFY changed)
    Q_PROPERTY(QString supportRecipient READ supportRecipient NOTIFY changed)
    Q_PROPERTY(bool emailBusy READ emailBusy NOTIFY changed)
    Q_PROPERTY(QString privacyStatement READ privacyStatement CONSTANT)
    Q_PROPERTY(bool sharingConsent READ sharingConsent WRITE setSharingConsent NOTIFY changed)
public:
    explicit ApplicationController(bool demo, const QString& configDirectory, const QString& outputDirectory = {},
                                   QObject* parent = nullptr);

    int page() const { return _page; }

    bool demo() const { return _demo; }

    bool busy() const { return _busy || _driver.busy(); }

    bool canNext() const;

    QString status() const { return _status; }

    QString deviceState() const { return _deviceState; }

    QString collectionState() const { return _collectionState; }

    QString emailState() const { return _emailState; }

    QString serial() const { return _displayedDevice().serial; }

    QString firmware() const { return _displayedDevice().firmware; }

    QString buildName() const { return _displayedDevice().build; }

    QString archivePath() const { return _archivePath; }

    QString archiveName() const;
    QString archiveSize() const;
    bool hasArchive() const;

    int completedTasks() const { return _completed; }

    int totalTasks() const { return _total; }

    QString operation() const { return _operation; }

    QVariantList devices() const { return _devices; }

    int selectedIndex() const { return _selected; }

    QString customerEmail() const { return _customerEmail; }

    QString issueDescription() const { return _description; }

    QString supportRecipient() const { return _config.supportRecipient(); }

    bool validCustomerEmail() const { return EmailManager::validEmail(_customerEmail); }

    bool emailBusy() const { return _mail.busy(); }

    QString privacyStatement() const;

    bool sharingConsent() const { return _sharingConsent; }

    void setSharingConsent(bool consent);

    void setCustomerEmail(const QString& email);
    void setIssueDescription(const QString& text);
    Q_INVOKABLE void start();
    Q_INVOKABLE void selectDevice(int index);
    Q_INVOKABLE void installDriver();
    Q_INVOKABLE void next();
    Q_INVOKABLE void back();
    Q_INVOKABLE void collectLogs();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void createEmailDraft(bool allowOversize = false);
    Q_INVOKABLE void copyEmailContent();
    Q_INVOKABLE void openLogFolder();
    Q_INVOKABLE void saveAs();
    Q_INVOKABLE void finish();
    Q_INVOKABLE void troubleshoot();
    Q_INVOKABLE void setDemoConnected(bool connected);
signals:
    void changed();
    void notice(const QString& title, const QString& message);
    void cancellationRequested();
    void attachmentWarning(const QString& message);
    void closeRequested();

private:
    friend class SamoTest;

    DeviceInfo _displayedDevice() const { return hasArchive() ? _archiveDevice : _device; }

    EmailRequest _emailRequest() const;
    void _refreshAdb();
    void _recoverUsb();
    void _resolveDevice(int index, bool userSelection);
    void _onDevices(const QVariantList& devices);
    void _deviceStatus(const QString& state, const QString& message);
    void _onAdb(quint64 id, bool ok, const QByteArray& output, const QString& error);
    ConfigManager _config;
    UsbManager _usb;
    DriverManager _driver;
    AdbManager _adb;
    LogCollector _collector;
    ArchiveManager _archive;
    EmailManager _mail;
    QTimer _poll;
    DeviceInfo _device, _collectDevice, _archiveDevice;
    QVariantList _devices, _pendingDevices;
    bool _usbRefreshPending = false;
    bool _exporting = false;
    bool _sharingConsent = false;
    QString _status, _operation, _archivePath, _outputDirectory, _customerEmail, _description, _retrySerial;
    QString _deviceState = QStringLiteral("Disconnected"), _collectionState = QStringLiteral("Idle"),
            _emailState = QStringLiteral("Ready");
    int _page = 0, _selected = -1, _completed = 0, _total = 0;
    bool _demo = false, _busy = false, _configValid = false, _started = false, _warnings = false, _cancelled = false;
    quint64 _request = 0;
    enum class AdbStage
    {
        None,
        Listing,
        Verifying
    };
    AdbStage _adbStage = AdbStage::None;
};
