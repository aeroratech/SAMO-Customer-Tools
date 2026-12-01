#include "DriverManager.h"

#include <QtConcurrent/QtConcurrent>
#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>

#include "core/ConfigManager.h"
#ifdef Q_OS_WIN
// clang-format off: Windows types must precede dependent SDK headers.
#include <windows.h>
#include <shellapi.h>
#include <wintrust.h>
#include <softpub.h>
// clang-format on
#endif
DriverManager::DriverManager(QObject* parent)
    : QObject(parent)
{
    connect(&_worker, &QFutureWatcher<OperationResult>::finished, this, [this] {
        const auto r = _worker.result();
        emit installationFinished(r.ok, r.message);
    });
}

DriverManager::~DriverManager()
{
    _worker.waitForFinished();
}

void DriverManager::installDriver(const QJsonObject& package, const QJsonObject& device, const QString& instance)
{
    if (busy()) {
        return;
    }
    const auto base = QCoreApplication::applicationDirPath();
    _worker.setFuture(QtConcurrent::run([package, device, instance, base] {
        OperationResult r;
        r.message =
            QObject::tr("Approved signed driver package is unavailable. Contact support for the official installer.");
        if (!package.value(QStringLiteral("approved")).toBool()) {
            return r;
        }
        const int iface = device.value(QStringLiteral("adbInterfaceNumber")).toInt(-1);
        if (iface < 0) {
            return r;
        }
        const auto match = QStringLiteral("VID_%1&PID_%2&MI_%3")
                               .arg(device.value(QStringLiteral("vid")).toString().mid(2),
                                    device.value(QStringLiteral("pid")).toString().mid(2),
                                    QString::number(iface, 16).rightJustified(2, QLatin1Char('0')));
        if (!instance.contains(match, Qt::CaseInsensitive)) {
            return r;
        }
        auto verifyFile = [&](const QString& pathKey, const QString& hashKey) {
            const auto relative = package.value(pathKey).toString();
            if (!ConfigManager::safeRelativePath(relative)) {
                return false;
            }
            QFile file(QDir(base).filePath(relative));
            if (!file.open(QIODevice::ReadOnly)) {
                return false;
            }
            QCryptographicHash hash(QCryptographicHash::Sha256);
            hash.addData(&file);
            return QString::fromLatin1(hash.result().toHex())
                       .compare(package.value(hashKey).toString(), Qt::CaseInsensitive) == 0;
        };
        if (!verifyFile(QStringLiteral("inf"), QStringLiteral("sha256")) ||
            !verifyFile(QStringLiteral("catalog"), QStringLiteral("catalogSha256"))) {
            return r;
        }
        const auto inf = QDir(base).absoluteFilePath(package.value(QStringLiteral("inf")).toString());
        QFile infFile(inf);
        infFile.open(QIODevice::ReadOnly);
        const auto infBytes = infFile.readAll();
        QString contents = QString::fromUtf8(infBytes);
        if (infBytes.startsWith(QByteArray::fromHex("fffe"))) {
            contents = QString::fromUtf16(reinterpret_cast<const char16_t*>(infBytes.constData() + 2),
                                          (infBytes.size() - 2) / 2);
        }
        if (!contents.contains(match, Qt::CaseInsensitive) ||
            !contents.contains(QFileInfo(package.value(QStringLiteral("catalog")).toString()).fileName(),
                               Qt::CaseInsensitive)) {
            return r;
        }
#ifdef Q_OS_WIN
        const auto catalog =
            QDir(base).absoluteFilePath(package.value(QStringLiteral("catalog")).toString()).toStdWString();
        WINTRUST_FILE_INFO fileInfo{};
        fileInfo.cbStruct = sizeof(fileInfo);
        fileInfo.pcwszFilePath = catalog.c_str();
        WINTRUST_DATA trust{};
        trust.cbStruct = sizeof(trust);
        trust.dwUIChoice = WTD_UI_NONE;
        trust.fdwRevocationChecks = WTD_REVOKE_NONE;
        trust.dwUnionChoice = WTD_CHOICE_FILE;
        trust.pFile = &fileInfo;
        trust.dwStateAction = WTD_STATEACTION_VERIFY;
        GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
        const LONG signature = WinVerifyTrust(nullptr, &action, &trust);
        trust.dwStateAction = WTD_STATEACTION_CLOSE;
        WinVerifyTrust(nullptr, &action, &trust);
        if (signature != ERROR_SUCCESS) {
            r.message = QObject::tr("Driver catalog signature could not be verified.");
            return r;
        }
        wchar_t system[MAX_PATH]{};
        GetSystemDirectoryW(system, MAX_PATH);
        const auto program = (QString::fromWCharArray(system) + QStringLiteral("/pnputil.exe")).toStdWString();
        const auto args =
            (QStringLiteral("/add-driver \"") + QDir::toNativeSeparators(inf) + QStringLiteral("\" /install"))
                .toStdWString();
        SHELLEXECUTEINFOW execute{};
        execute.cbSize = sizeof(execute);
        execute.fMask = SEE_MASK_NOCLOSEPROCESS;
        execute.lpVerb = L"runas";
        execute.lpFile = program.c_str();
        execute.lpParameters = args.c_str();
        execute.nShow = SW_SHOW;
        if (!ShellExecuteExW(&execute)) {
            r.message = GetLastError() == ERROR_CANCELLED
                            ? QObject::tr("Driver installation cancelled at the Windows permission prompt.")
                            : QObject::tr("Windows could not start driver installation.");
            return r;
        }
        const DWORD wait = WaitForSingleObject(execute.hProcess, 120000);
        DWORD exitCode = 1;
        if (wait == WAIT_OBJECT_0)
            GetExitCodeProcess(execute.hProcess, &exitCode);
        CloseHandle(execute.hProcess);
        r.ok = wait == WAIT_OBJECT_0 && (exitCode == 0 || exitCode == 3010);
        r.message =
            r.ok ? QObject::tr("Driver package processed. Reconnect if needed; checking the device again.")
                 : QObject::tr(
                       "Driver installation failed or is still running. Reconnect or restart Windows if requested.");
#else
        r.message = QObject::tr("Driver installation requires Windows x64.");
#endif
        return r;
    }));
}
