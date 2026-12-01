#pragma once
#include <QtCore/QFutureWatcher>
#include <QtCore/QObject>

#include "core/DeviceInfo.h"

struct EmailRequest
{
    QString recipient, customer, description, attachment;
    DeviceInfo device;
};

/// Opens a local compose dialog with an attachment; never sends mail automatically.
class EmailManager : public QObject
{
    Q_OBJECT
public:
    explicit EmailManager(QObject* parent = nullptr);
    ~EmailManager() override;
    static bool validEmail(const QString& email);
    static QString subject(const EmailRequest& request);
    static QString body(const EmailRequest& request);
    void createDraft(const EmailRequest& request);

    bool busy() const { return _worker.isRunning(); }

signals:
    void draftResult(const QString& state, const QString& message);

private:
    QFutureWatcher<OperationResult> _worker;
};
