#pragma once
#include <QtCore/QFutureWatcher>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>

#include "core/DeviceInfo.h"

/// Installs only an approved signed interface driver through the Windows UAC prompt.
class DriverManager : public QObject
{
    Q_OBJECT
public:
    explicit DriverManager(QObject* parent = nullptr);
    ~DriverManager() override;
    void installDriver(const QJsonObject& package, const QJsonObject& device, const QString& instance);

    bool busy() const { return _worker.isRunning(); }

signals:
    void installationFinished(bool ok, const QString& message);

private:
    QFutureWatcher<OperationResult> _worker;
};
