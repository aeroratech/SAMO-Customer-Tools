#pragma once
#include <atomic>
#include <memory>

#include <QtCore/QFutureWatcher>
#include <QtCore/QObject>

#include "core/DeviceInfo.h"

/// Publishes ZIP files only after worker-thread integrity verification.
class ArchiveManager : public QObject
{
    Q_OBJECT
public:
    explicit ArchiveManager(QObject* parent = nullptr);
    ~ArchiveManager() override;
    void createArchive(const QString& workspace, const QString& destination);
    void copyArchive(const QString& source, const QString& destination);
    void cancel();
    static bool verifyArchive(const QString& path);
signals:
    void verifying();
    void finished(bool ok, const QString& path, const QString& error);

private:
    QFutureWatcher<OperationResult> _worker;
    std::shared_ptr<std::atomic_bool> _cancel;
};
