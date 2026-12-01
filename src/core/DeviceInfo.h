#pragma once
#include <QtCore/QMap>
#include <QtCore/QMetaType>
#include <QtCore/QString>

struct OperationResult
{
    bool ok = false;
    QString code;
    QString message;
    QString details;
};

struct DeviceInfo
{
    QString serial, product, brand, firmware, build, usbPath;

    static DeviceInfo parseVersion(const QString& text)
    {
        QMap<QString, QString> values;
        for (const auto& line : text.split(QLatin1Char('\n'))) {
            const int equal = line.indexOf(QLatin1Char('='));
            if (equal > 0) {
                values.insert(line.left(equal).trimmed(), line.mid(equal + 1).trimmed());
            }
        }
        DeviceInfo d;
        d.product = values.value(QStringLiteral("PRODUCTNAME"));
        d.brand = values.value(QStringLiteral("PRODUCTBRAND"));
        d.firmware = values.value(QStringLiteral("SDK_VERSION"));
        d.build = values.value(QStringLiteral("BUILDNAME"));
        return d;
    }
};
Q_DECLARE_METATYPE(DeviceInfo)
