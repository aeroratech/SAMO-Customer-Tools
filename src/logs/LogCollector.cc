#include "LogCollector.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QLoggingCategory>
#include <QtCore/QSaveFile>
#include <QtCore/QStorageInfo>

Q_LOGGING_CATEGORY(LogCollectorLog, "Logs.LogCollector")

LogCollector::LogCollector(QObject* parent, const QString& adbExecutable)
    : QObject(parent)
    , _adb(this, adbExecutable)
{
    connect(&_adb, &AdbManager::finished, this,
            [this](quint64 id, bool ok, const QByteArray& out, const QString& error) {
                if (!_pendingError.isEmpty()) {
                    const auto pending = _pendingError;
                    _pendingError.clear();
                    _workspace.reset();
                    emit finished(false, _warnings, pending);
                } else if (_busy && id == _request) {
                    _itemDone(ok, out, error);
                }
            });
    _limits.setInterval(500);
    connect(&_limits, &QTimer::timeout, this, [this] {
        bool safe = true;
        const auto size = _workspaceBytes(&safe);
        if (!safe || size > _config.maxBytes() || QStorageInfo(workspace()).bytesAvailable() < 8 * 1024 * 1024) {
            _fail(tr("Collection stopped: unsafe file, size limit or insufficient disk space."));
        }
    });
}

qint64 LogCollector::_workspaceBytes(bool* safe) const
{
    qint64 size = 0;
    const auto root = QDir(workspace()).canonicalPath();
    QDirIterator it(workspace(), QDir::Files | QDir::Dirs | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const auto info = it.fileInfo();
        if (info.isSymLink() || !info.canonicalFilePath().startsWith(root + QLatin1Char('/'))) {
            if (safe) {
                *safe = false;
            }
            return size;
        }
        if (info.isFile()) {
            size += info.size();
        }
    }
    return size;
}

void LogCollector::start(const DeviceInfo& device, const ConfigManager& config, bool demo)
{
    if (busy()) {
        return;
    }
    if (!config.isValid()) {
        emit finished(false, false, tr("Diagnostic configuration is invalid."));
        return;
    }
    _config = config;
    _device = device;
    _demo = demo;
    _busy = true;
    ++_generation;
    _index = 0;
    _results = {};
    _items = config.items();
    _warnings = false;
    if (!demo && !config.logsApproved()) {
        _fail(tr("The production log profile has not been approved."));
        return;
    }
    _workspace = std::make_unique<QTemporaryDir>(QDir::tempPath() + QStringLiteral("/samo-XXXXXX"));
    if (!_workspace->isValid()) {
        _fail(tr("Unable to create a temporary workspace."));
        return;
    }
    if (QStorageInfo(workspace()).bytesAvailable() < config.maxBytes() * 2 + 8 * 1024 * 1024) {
        _fail(tr("Insufficient free space for the configured collection limit."));
        return;
    }
    _limits.start();
    _nextItem();
}

void LogCollector::_fail(const QString& error)
{
    qCWarning(LogCollectorLog) << "Collection stopped:" << error;
    if (!_busy) {
        return;
    }
    _busy = false;
    _limits.stop();
    ++_generation;
    _request = 0;
    if (_adb.busy()) {
        _pendingError = error;
        _adb.cancel();
        return;
    }
    // Temporary diagnostics may contain private data; remove all partial payloads on failure/cancel.
    _workspace.reset();
    emit finished(false, _warnings, error);
}

void LogCollector::cancel()
{
    _fail(tr("Collection cancelled. Partial diagnostic data was removed."));
}

void LogCollector::_nextItem()
{
    if (!_busy) {
        return;
    }
    if (_index == _items.size()) {
        QJsonObject manifest{{QStringLiteral("schemaVersion"), 1},
                             {QStringLiteral("toolVersion"), QStringLiteral(SAMO_VERSION)},
                             {QStringLiteral("product"), _device.product},
                             {QStringLiteral("serial"), _device.serial},
                             {QStringLiteral("firmware"), _device.firmware},
                             {QStringLiteral("build"), _device.build},
                             {QStringLiteral("collectedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                             {QStringLiteral("profileVersion"), _config.profileVersion()},
                             {QStringLiteral("demo"), _demo},
                             {QStringLiteral("completionStatus"),
                              _warnings ? QStringLiteral("CompletedWithWarnings") : QStringLiteral("Completed")},
                             {QStringLiteral("items"), _results}};
        QSaveFile file(QDir(workspace()).filePath(QStringLiteral("manifest.json")));
        const auto bytes = QJsonDocument(manifest).toJson();
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            _fail(tr("Could not write the collection manifest."));
            return;
        }
        QDir().mkpath(QDir(workspace()).filePath(QStringLiteral("tool")));
        QFile log(QDir(workspace()).filePath(QStringLiteral("tool/collection.log")));
        if (!log.open(QIODevice::WriteOnly)) {
            _fail(tr("Could not write the collection record."));
            return;
        }
        log.write(_demo ? "DEMO: synthetic diagnostics; no device was accessed.\n"
                        : "Read-only allowlisted collection completed. See manifest.json for item outcomes.\n");
        log.close();
        _busy = false;
        _limits.stop();
        emit finished(true, _warnings, {});
        return;
    }
    const auto item = _items.at(_index).toObject();
    emit progress(_index, _items.size(), tr("Collecting %1").arg(item.value(QStringLiteral("id")).toString()));
    const auto local = QDir(workspace()).filePath(item.value(QStringLiteral("local")).toString());
    // Keep the destination itself absent so ADB does not add a second camera directory.
    if (!QDir().mkpath(QFileInfo(local).absolutePath())) {
        _fail(tr("Cannot create the local log folder."));
        return;
    }
    if (_demo) {
        const auto generation = _generation;
        const bool cameraDirectory = item.value(QStringLiteral("remote")).toString() == QStringLiteral("/data/camera");
        QTimer::singleShot(80, this, [this, generation, local, cameraDirectory] {
            if (!_busy || generation != _generation) {
                return;
            }
            const QByteArray bytes("DEMO diagnostic sample - no real customer data.\n");
            const QStringList files = cameraDirectory
                                          ? QStringList{QDir(local).filePath(QStringLiteral("log/demo.log")),
                                                        QDir(local).filePath(QStringLiteral("usb_disconnect.log"))}
                                          : QStringList{local};
            bool ok = true;
            for (const auto& path : files) {
                QFile file(path);
                ok = QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(QIODevice::WriteOnly) &&
                     file.write(bytes) == bytes.size() && ok;
            }
            _itemDone(ok, bytes, tr("Could not write demo diagnostics."));
        });
        return;
    }
    if (item.value(QStringLiteral("type")).toString() == QStringLiteral("pull")) {
        _request =
            _adb.pull(_device.serial, item.value(QStringLiteral("remote")).toString(), local, _config.timeoutMs());
    } else {
        QStringList args;
        for (const auto& a : item.value(QStringLiteral("args")).toArray()) {
            args.append(a.toString());
        }
        _request = _adb.executeShell(_device.serial, args, _config.timeoutMs());
    }
    if (!_request) {
        _fail(tr("ADB is busy or the diagnostic request is not allowed. Retry after reconnecting."));
    }
}

void LogCollector::_itemDone(bool ok, const QByteArray& output, const QString& error)
{
    const auto item = _items.at(_index).toObject();
    const auto relative = item.value(QStringLiteral("local")).toString();
    const auto local = QDir(workspace()).filePath(relative);
    if (ok && item.value(QStringLiteral("type")).toString() == QStringLiteral("shell")) {
        QSaveFile file(local);
        ok = file.open(QIODevice::WriteOnly) && file.write(output) == output.size() && file.commit();
    }
    if (ok && item.value(QStringLiteral("remote")).toString() == QStringLiteral("/data/camera") &&
        !QFileInfo(local).isDir()) {
        ok = false;
    }
    if (ok && !QFileInfo::exists(local)) {
        ok = false;
    }
    bool safe = true;
    const auto bytes = _workspaceBytes(&safe);
    if (!safe || bytes > _config.maxBytes()) {
        _fail(tr("Collected logs exceeded the limit or contained unsafe paths."));
        return;
    }
    if (!ok && item.value(QStringLiteral("required")).toBool()) {
        _fail(tr("Required item %1 failed. %2").arg(item.value(QStringLiteral("id")).toString(), error));
        return;
    }
    if (!ok) {
        _warnings = true;
        if (QFileInfo(local).isDir()) {
            QDir(local).removeRecursively();
        } else {
            QFile::remove(local);
        }
    }
    qint64 itemSize = 0;
    if (QFileInfo(local).isFile()) {
        itemSize = QFileInfo(local).size();
    } else {
        QDirIterator it(local, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            itemSize += it.fileInfo().size();
        }
    }
    _results.append(QJsonObject{{QStringLiteral("id"), item.value(QStringLiteral("id"))},
                                {QStringLiteral("path"), relative},
                                {QStringLiteral("status"), ok ? QStringLiteral("ok") : QStringLiteral("warning")},
                                {QStringLiteral("error"), ok ? QString() : error},
                                {QStringLiteral("size"), double(itemSize)}});
    ++_index;
    emit progress(_index, _items.size(), tr("Collected %1 of %2 tasks").arg(_index).arg(_items.size()));
    const auto generation = _generation;
    QTimer::singleShot(0, this, [this, generation] {
        if (_busy && generation == _generation) {
            _nextItem();
        }
    });
}
