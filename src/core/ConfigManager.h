#pragma once
#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>

/// Validates installation-owned configuration before enabling any production operation.
class ConfigManager
{
public:
    bool isValid() const { return _valid; }

    bool load(const QString& directory);

    bool productionReady() const { return _devices.value(QStringLiteral("productionConfirmed")).toBool(); }

    bool connectionEnabled() const { return _devices.value(QStringLiteral("connectionEnabled")).toBool(); }

    bool logsApproved() const { return _logs.value(QStringLiteral("approved")).toBool(); }

    QString supportRecipient() const { return _support.value(QStringLiteral("recipient")).toString(); }

    qint64 warningBytes() const
    {
        return qint64(_support.value(QStringLiteral("attachmentWarningBytes")).toDouble(20000000));
    }

    qint64 maxBytes() const { return qint64(_logs.value(QStringLiteral("maxCollectionBytes")).toDouble(200000000)); }

    int timeoutMs() const { return _logs.value(QStringLiteral("operationTimeoutMs")).toInt(60000); }

    int profileVersion() const { return _logs.value(QStringLiteral("profileVersion")).toInt(1); }

    QJsonArray items() const { return _logs.value(QStringLiteral("items")).toArray(); }

    QJsonObject deviceProfile() const
    {
        const auto profiles = _devices.value(QStringLiteral("devices")).toArray();
        return profiles.isEmpty() ? QJsonObject() : profiles.first().toObject();
    }

    QJsonObject driverProfile() const { return _devices.value(QStringLiteral("driver")).toObject(); }

    QString error() const { return _error; }

    static bool safeRelativePath(const QString& path);
    static bool allowedPullPath(const QString& path);
    static bool allowedCommand(const QStringList& args);

private:
    bool _valid = false;
    QJsonObject _devices, _logs, _support;
    QString _error;
};
