#include "CodingStyle.h"

#include <QtCore/QRegularExpression>

Q_LOGGING_CATEGORY(CodingStyleLog, "Core.CodingStyle")

CodingStyle::CodingStyle(QObject* parent)
    : QObject(parent)
{}

void CodingStyle::setSerial(const QString& serial)
{
    if (!_isValidSerial(serial)) {
        qCWarning(CodingStyleLog) << "Invalid device serial format";
        return;
    }
    if (_serial != serial) {
        _serial = serial;
        emit serialChanged();
    }
}

bool CodingStyle::_isValidSerial(const QString& serial) const
{
    static const QRegularExpression FORMAT(QStringLiteral("^[A-Za-z0-9_-]+$"));
    return FORMAT.match(serial).hasMatch();
}
