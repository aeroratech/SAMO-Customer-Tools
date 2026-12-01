#pragma once
#include <memory>

#include <QtCore/QObject>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>

#include "adb/AdbManager.h"
#include "core/ConfigManager.h"
#include "core/DeviceInfo.h"

/// Collects an approved read-only profile into an isolated, disposable workspace.
class LogCollector : public QObject
{
    Q_OBJECT
public:
    explicit LogCollector(QObject* parent = nullptr, const QString& adbExecutable = {});
    void start(const DeviceInfo& device, const ConfigManager& config, bool demo);
    void cancel();

    QString workspace() const { return _workspace ? _workspace->path() : QString(); }

    void cleanup() { _workspace.reset(); }

    bool busy() const { return _busy || !_pendingError.isEmpty(); }

signals:
    void progress(int completed, int total, const QString& operation);
    void finished(bool ok, bool warnings, const QString& error);

private:
    void _nextItem();
    void _itemDone(bool ok, const QByteArray& output, const QString& error);
    void _fail(const QString& error);
    qint64 _workspaceBytes(bool* safe = nullptr) const;
    AdbManager _adb;
    QTimer _limits;
    std::unique_ptr<QTemporaryDir> _workspace;
    ConfigManager _config;
    DeviceInfo _device;
    QString _pendingError;
    QJsonArray _results, _items;
    int _index = 0;
    quint64 _request = 0, _generation = 0;
    bool _busy = false, _demo = false, _warnings = false;
};
