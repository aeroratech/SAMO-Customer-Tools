#pragma once

#include <QtCore/QLoggingCategory>
#include <QtCore/QObject>
#include <QtCore/QString>

Q_DECLARE_LOGGING_CATEGORY(CodingStyleLog)

/// Demonstrates Samo Customer Tools naming and QObject property conventions.
class CodingStyle : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serial READ serial WRITE setSerial NOTIFY serialChanged)

public:
    explicit CodingStyle(QObject* parent = nullptr);

    enum class DeviceState
    {
        Disconnected,
        Connected
    };

    QString serial() const { return _serial; }

    void setSerial(const QString& serial);

signals:
    void serialChanged();

private:
    [[nodiscard]] bool _isValidSerial(const QString& serial) const;

    QString _serial;
};
