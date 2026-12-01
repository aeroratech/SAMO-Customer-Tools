#pragma once
#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtCore/QVariantList>

/// Discovers only the configured Windows ADB interface without requiring a working driver.
class UsbManager : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit UsbManager(QObject* parent = nullptr);
    ~UsbManager() override;
    void startMonitoring(const QJsonObject& profile);
    void stopMonitoring();
    QVariantList enumerateDevices() const;
    bool nativeEventFilter(const QByteArray&, void*, qintptr*) override;
signals:
    void devicesChanged(const QVariantList& devices);

private:
    QTimer _poll, _debounce;
    QJsonObject _profile;
    QVariantList _last;
    void* _notification = nullptr;
};
