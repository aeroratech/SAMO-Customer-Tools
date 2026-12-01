#include "EmailManager.h"

#include <QtConcurrent/QtConcurrent>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#ifdef Q_OS_WIN
// clang-format off: Windows types must precede dependent SDK headers.
#include <windows.h>
#include <mapi.h>
// clang-format on
#endif
EmailManager::EmailManager(QObject* parent)
    : QObject(parent)
{
    connect(&_worker, &QFutureWatcher<OperationResult>::finished, this, [this] {
        auto r = _worker.result();
        emit draftResult(r.code, r.message);
    });
}

EmailManager::~EmailManager()
{
    _worker.waitForFinished();
}

bool EmailManager::validEmail(const QString& email)
{
    static const QRegularExpression pattern(QStringLiteral(
        "^[A-Za-z0-9.!#$%&'*+/"
        "=?^_`{|}~-]+@[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?(?:\\.[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?)+$"));
    return email.size() <= 254 && pattern.match(email).hasMatch();
}

QString EmailManager::subject(const EmailRequest& r)
{
    return QStringLiteral("[SAMO Technical Support] Diagnostic Logs – %1").arg(r.device.serial);
}

QString EmailManager::body(const EmailRequest& r)
{
    return QStringLiteral(
               "Dear SAMO Support Team,\n\nPlease find the diagnostic logs attached.\n\nCustomer Email: %1\nProduct: "
               "SAMO\nSerial Number: %2\nFirmware Version: %3\nCustomer Tools Version: %4\n\nIssue "
               "Description:\n%5\n\nAttachment: %6\n")
        .arg(r.customer, r.device.serial, r.device.firmware, QStringLiteral(SAMO_VERSION), r.description,
             QFileInfo(r.attachment).fileName());
}

void EmailManager::createDraft(const EmailRequest& request)
{
    if (busy()) {
        return;
    }
    _worker.setFuture(QtConcurrent::run([request] {
        OperationResult result;
        result.code = QStringLiteral("ManualRequired");
        result.message = QObject::tr(
            "Open your mail client or webmail, paste the copied email content, and attach the ZIP manually. The "
            "archive is saved locally.");
        if (!validEmail(request.recipient) || !validEmail(request.customer) || !QFileInfo::exists(request.attachment)) {
            return result;
        }
#ifdef Q_OS_WIN
        // Load only the system MAPI DLL; never resolve it relative to the working directory.
        wchar_t system[MAX_PATH]{};
        GetSystemDirectoryW(system, MAX_PATH);
        const auto path = (QString::fromWCharArray(system) + QStringLiteral("/mapi32.dll")).toStdWString();
        HMODULE module = LoadLibraryW(path.c_str());
        if (!module)
            return result;
        auto send = reinterpret_cast<LPMAPISENDMAILW>(GetProcAddress(module, "MAPISendMailW"));
        if (!send) {
            FreeLibrary(module);
            return result;
        }
        auto recipient = (QStringLiteral("SMTP:") + request.recipient).toStdWString();
        auto title = subject(request).toStdWString(), text = body(request).toStdWString();
        auto attachment = QDir::toNativeSeparators(request.attachment).toStdWString();
        auto filename = QFileInfo(request.attachment).fileName().toStdWString();
        MapiRecipDescW to{};
        to.ulRecipClass = MAPI_TO;
        to.lpszAddress = recipient.data();
        MapiFileDescW file{};
        file.nPosition = ULONG(-1);
        file.lpszPathName = attachment.data();
        file.lpszFileName = filename.data();
        MapiMessageW message{};
        message.lpszSubject = title.data();
        message.lpszNoteText = text.data();
        message.nRecipCount = 1;
        message.lpRecips = &to;
        message.nFileCount = 1;
        message.lpFiles = &file;
        const auto code = send(0, 0, &message, MAPI_DIALOG | MAPI_LOGON_UI, 0);
        FreeLibrary(module);
        if (code == SUCCESS_SUCCESS) {
            result.code = QStringLiteral("DraftOpened");
            result.message =
                QObject::tr("The mail client handled the compose request. Confirm delivery in your mail client.");
        } else if (code == MAPI_E_USER_ABORT) {
            result.code = QStringLiteral("Ready");
            result.message = QObject::tr("Email composition cancelled. Your ZIP remains available.");
        }
#endif
        return result;
    }));
}
