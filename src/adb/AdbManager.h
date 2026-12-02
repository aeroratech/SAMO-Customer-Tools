#pragma once
#include <QtCore/QObject>
#include <QtCore/QProcess>
#include <QtCore/QTimer>

/// Runs bounded, serial-specific ADB requests; completion means the child has stopped.
class AdbManager : public QObject
{
    Q_OBJECT
public:
    explicit AdbManager(QObject* parent = nullptr, const QString& executable = {});

    bool busy() const { return _active; }

    quint64 listDevices();
    quint64 verifyDevice(const QString& serial);
    quint64 executeShell(const QString& serial, const QStringList& args, int timeoutMs);
    quint64 pull(const QString& serial, const QString& remote, const QString& local, int timeoutMs);
    void cancel();
    static bool matchesUsbTransport(const QString& line, const QString& physicalSerial, bool windowsNativeMapping);
    static QStringList usbSerials(const QByteArray& output);
signals:
    void finished(quint64 id, bool ok, const QByteArray& output, const QString& error);

private:
    friend class SamoTest;
    quint64 _run(const QStringList& args, int timeoutMs);
    void _complete(bool ok, const QString& error);
    QProcess _process;
    QTimer _timeout;
    QString _executable;
    QByteArray _output, _errors;
    quint64 _id = 0;
    bool _active = false;
    QString _pendingError;
};
