#include "ConfigManager.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>
#include <QtCore/QSet>

bool ConfigManager::safeRelativePath(const QString& path)
{
    if (path.isEmpty() || path.startsWith(QLatin1Char('/')) || path.contains(QLatin1Char('\\')) ||
        path.contains(QLatin1Char(':')) || path.contains(QChar::Null)) {
        return false;
    }
    static const QRegularExpression reserved(QStringLiteral("^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\\..*)?$"),
                                             QRegularExpression::CaseInsensitiveOption);
    for (const auto& part : path.split(QLatin1Char('/'))) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..") ||
            part.endsWith(QLatin1Char('.')) || part.endsWith(QLatin1Char(' ')) || reserved.match(part).hasMatch()) {
            return false;
        }
        for (const auto ch : part) {
            if (ch.unicode() < 32 || QStringLiteral("<>\"|?*").contains(ch)) {
                return false;
            }
        }
    }
    return true;
}

bool ConfigManager::allowedPullPath(const QString& path)
{
    return path == QStringLiteral("/etc/aerora-version") || path == QStringLiteral("/etc/gimbal-version") ||
           path == QStringLiteral("/data/camera");
}

bool ConfigManager::allowedCommand(const QStringList& args)
{
    const QList<QStringList> approved = {{QStringLiteral("dmesg")},
                                         {QStringLiteral("systemctl"), QStringLiteral("--failed")},
                                         {QStringLiteral("uname"), QStringLiteral("-a")},
                                         {QStringLiteral("df"), QStringLiteral("-h")},
                                         {QStringLiteral("free"), QStringLiteral("-m")},
                                         {QStringLiteral("journalctl"), QStringLiteral("-b"),
                                          QStringLiteral("--no-pager"), QStringLiteral("-n"), QStringLiteral("500")}};
    return approved.contains(args);
}

bool ConfigManager::load(const QString& directory)
{
    _valid = false;
    const auto rollback = qScopeGuard([this] {
        if (!_valid) {
            _devices = {};
            _logs = {};
            _support = {};
        }
    });
    _error.clear();
    auto read = [&](const QString& name, QJsonObject& object) {
        QFile f(QDir(directory).filePath(name));
        QJsonParseError e;
        if (!f.open(QIODevice::ReadOnly)) {
            _error = QObject::tr("Cannot read configuration: %1").arg(name);
            return false;
        }
        const auto doc = QJsonDocument::fromJson(f.readAll(), &e);
        if (e.error != QJsonParseError::NoError || !doc.isObject()) {
            _error = QObject::tr("Invalid JSON: %1").arg(name);
            return false;
        }
        object = doc.object();
        return true;
    };
    if (!read(QStringLiteral("devices.json"), _devices) || !read(QStringLiteral("logs.json"), _logs) ||
        !read(QStringLiteral("support.json"), _support)) {
        return false;
    }
    auto invalid = [&](const QString& reason) {
        _error = reason;
        return false;
    };
    if (_devices.value(QStringLiteral("devices")).toArray().size() != 1) {
        return invalid(QObject::tr("Exactly one validated SAMO device profile is required."));
    }
    const auto profile = deviceProfile();
    const QRegularExpression hex(QStringLiteral("^0x[0-9A-Fa-f]{4}$"));
    if (!hex.match(profile.value(QStringLiteral("vid")).toString()).hasMatch() ||
        !hex.match(profile.value(QStringLiteral("pid")).toString()).hasMatch() ||
        profile.value(QStringLiteral("product")).toString() != QStringLiteral("SAMO") ||
        profile.value(QStringLiteral("versionFile")).toString() != QStringLiteral("/etc/aerora-version")) {
        return invalid(QObject::tr("Invalid SAMO USB or identity profile."));
    }
    if (_devices.contains(QStringLiteral("connectionEnabled")) &&
        !_devices.value(QStringLiteral("connectionEnabled")).isBool()) {
        return invalid(QObject::tr("Invalid USB connection enable flag."));
    }
    if (profile.contains(QStringLiteral("pids"))) {
        if (!profile.value(QStringLiteral("pids")).isArray() ||
            profile.value(QStringLiteral("pids")).toArray().isEmpty()) {
            return invalid(QObject::tr("The accepted USB PID list must not be empty."));
        }
        QSet<QString> pids;
        for (const auto& value : profile.value(QStringLiteral("pids")).toArray()) {
            const auto pid = value.toString().toUpper();
            if (!hex.match(value.toString()).hasMatch() || pids.contains(pid)) {
                return invalid(QObject::tr("Invalid or duplicate USB PID."));
            }
            pids.insert(pid);
        }
        if (!pids.contains(profile.value(QStringLiteral("pid")).toString().toUpper())) {
            return invalid(QObject::tr("The primary USB PID must be present in the accepted PID list."));
        }
    }
    if (productionReady() && (profile.value(QStringLiteral("adbInterfaceNumber")).toInt(-1) < 0 ||
                              profile.value(QStringLiteral("adbInterfaceNumber")).toInt() > 255)) {
        return invalid(QObject::tr("Confirm the production ADB interface number first."));
    }
    if (maxBytes() < 1024 || maxBytes() > 2000000000LL || timeoutMs() < 1000 || timeoutMs() > 600000 ||
        items().isEmpty()) {
        return invalid(QObject::tr("Invalid collection limits or empty profile."));
    }
    QSet<QString> ids;
    QStringList paths;
    for (const auto& value : items()) {
        const auto item = value.toObject();
        const auto id = item.value(QStringLiteral("id")).toString();
        const auto local = item.value(QStringLiteral("local")).toString();
        const auto folded = local.toCaseFolded();
        if (folded == QStringLiteral("tool") || folded.startsWith(QStringLiteral("tool/")) ||
            folded == QStringLiteral("manifest.json") || folded.startsWith(QStringLiteral("manifest.json/"))) {
            return invalid(QObject::tr("Log outputs conflict with reserved metadata paths."));
        }
        if (id.isEmpty() || ids.contains(id) || !safeRelativePath(local) || local.startsWith(QStringLiteral("tool/")) ||
            local == QStringLiteral("manifest.json")) {
            return invalid(QObject::tr("Invalid or duplicate log item path/id."));
        }
        for (const auto& other : paths) {
            if (local.compare(other, Qt::CaseInsensitive) == 0 ||
                local.startsWith(other + QLatin1Char('/'), Qt::CaseInsensitive) ||
                other.startsWith(local + QLatin1Char('/'), Qt::CaseInsensitive)) {
                return invalid(QObject::tr("Overlapping log output paths."));
            }
        }
        ids.insert(id);
        paths.append(local);
        const auto type = item.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("shell")) {
            QStringList args;
            for (const auto& a : item.value(QStringLiteral("args")).toArray()) {
                args.append(a.toString());
            }
            if (!allowedCommand(args)) {
                return invalid(QObject::tr("Log command is outside the read-only allowlist."));
            }
        } else if (type == QStringLiteral("pull")) {
            const auto remote = item.value(QStringLiteral("remote")).toString();
            if (!allowedPullPath(remote)) {
                return invalid(QObject::tr("Remote path is outside the diagnostic allowlist."));
            }
        } else {
            return invalid(QObject::tr("Unsupported log item type."));
        }
    }
    _valid = true;
    return true;
}
