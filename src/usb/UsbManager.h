#pragma once

#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/QFutureWatcher>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtCore/QVariantList>

/// Discovers matching libusb devices asynchronously without claiming USB interfaces.
class UsbManager : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit UsbManager(QObject* parent = nullptr);
    ~UsbManager() override;
    void startMonitoring(const QJsonObject& profile);
    void stopMonitoring();
    void refresh();
    bool nativeEventFilter(const QByteArray&, void*, qintptr*) override;
    static bool matchesDevice(quint16 vid, quint16 pid, const QJsonObject& profile);
signals:
    void devicesChanged(const QVariantList& devices);
    void discoveryFailed(const QString& message);

private:
    friend class SamoTest;

    struct ScanResult
    {
        QVariantList devices;
        QString error;
    };

    static ScanResult _enumerate(const QJsonObject& profile);
    static QVariantMap _nativeCandidate(const QString& instance, const QJsonObject& profile);
    QFutureWatcher<ScanResult> _scan;
    QTimer _poll, _debounce;
    QJsonObject _profile;
    QVariantList _last;
    quint64 _generation = 0, _scanGeneration = 0;
    bool _monitoring = false, _scanPending = false, _hasSnapshot = false;
    void* _notification = nullptr;
};
