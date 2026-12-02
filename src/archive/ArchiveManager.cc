#include "ArchiveManager.h"

#include <zip.h>
#include <zlib.h>

#include <QtConcurrent/QtConcurrent>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QTemporaryDir>

#include "core/ConfigManager.h"

ArchiveManager::ArchiveManager(QObject* parent)
    : QObject(parent)
{
    connect(&_worker, &QFutureWatcher<OperationResult>::finished, this, [this] {
        const auto r = _worker.result();
        emit finished(r.ok, r.details, r.message);
    });
}

ArchiveManager::~ArchiveManager()
{
    cancel();
    _worker.waitForFinished();
}

void ArchiveManager::cancel()
{
    if (_cancel) {
        _cancel->store(true);
    }
}

bool ArchiveManager::verifyArchive(const QString& path)
{
    int error = 0;
    auto archive = zip_open(path.toUtf8().constData(), ZIP_RDONLY | ZIP_CHECKCONS, &error);
    if (!archive) {
        return false;
    }
    bool valid = zip_get_num_entries(archive, 0) > 0;
    char buffer[65536];
    for (zip_uint64_t i = 0; valid && i < zip_uint64_t(zip_get_num_entries(archive, 0)); ++i) {
        zip_stat_t stat;
        zip_stat_init(&stat);
        if (zip_stat_index(archive, i, 0, &stat) != 0 || !stat.name) {
            valid = false;
            break;
        }
        auto relative = QString::fromUtf8(stat.name);
        const bool directory = relative.endsWith(QLatin1Char('/'));
        if (directory) {
            relative.chop(1);
        }
        if (!ConfigManager::safeRelativePath(relative)) {
            valid = false;
            break;
        }
        if (directory) {
            valid = stat.size == 0 && stat.crc == 0;
            continue;
        }
        auto file = zip_fopen_index(archive, i, 0);
        if (!file) {
            valid = false;
            break;
        }
        zip_uint64_t total = 0;
        quint32 crc = crc32(0, nullptr, 0);
        zip_int64_t n;
        while ((n = zip_fread(file, buffer, sizeof(buffer))) > 0) {
            total += zip_uint64_t(n);
            crc = crc32(crc, reinterpret_cast<const Bytef*>(buffer), uInt(n));
        }
        valid = n == 0 && total == stat.size && crc == stat.crc;
        if (zip_fclose(file) != 0) {
            valid = false;
        }
    }
    if (zip_close(archive) != 0) {
        zip_discard(archive);
        valid = false;
    }
    return valid;
}

void ArchiveManager::createArchive(const QString& workspace, const QString& destination)
{
    if (_worker.isRunning()) {
        return;
    }
    _cancel = std::make_shared<std::atomic_bool>(false);
    const auto cancel = _cancel;
    _worker.setFuture(QtConcurrent::run([this, workspace, destination, cancel] {
        OperationResult result;
        result.message = QObject::tr("Unable to create a verified archive. Check disk space and folder permissions.");
        if (QFileInfo::exists(destination) || !QDir().mkpath(QFileInfo(destination).absolutePath())) {
            return result;
        }
        // QTemporaryFile retains its handle after close(), blocking libzip replacement on Windows.
        QTemporaryDir temporary(QFileInfo(destination).absolutePath() + QStringLiteral("/.samo-XXXXXX"));
        if (!temporary.isValid()) {
            result.message =
                QObject::tr("Cannot create the temporary archive directory: %1").arg(temporary.errorString());
            return result;
        }
        const QString tempPath = temporary.filePath(QStringLiteral("archive.zip"));
        int error = 0;
        auto archive = zip_open(tempPath.toUtf8().constData(), ZIP_CREATE | ZIP_EXCL, &error);
        if (!archive) {
            return result;
        }
        QDir root(workspace);
        QDirIterator it(workspace, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);
        bool ok = true;
        int files = 0;
        while (it.hasNext()) {
            it.next();
            const auto info = it.fileInfo();
            const auto relative = root.relativeFilePath(info.filePath());
            if (cancel->load() || info.isSymLink() || !ConfigManager::safeRelativePath(relative)) {
                ok = false;
                break;
            }
            if (info.isDir()) {
                if (zip_dir_add(archive, relative.toUtf8().constData(), ZIP_FL_ENC_UTF_8) < 0) {
                    ok = false;
                    break;
                }
                continue;
            }
            if (!info.isFile() || !info.canonicalFilePath().startsWith(root.canonicalPath() + QLatin1Char('/'))) {
                ok = false;
                break;
            }
            // File-backed sources keep large approved collections off the UI thread and out of RAM.
#ifdef Q_OS_WIN
            const auto nativePath = QDir::toNativeSeparators(info.absoluteFilePath()).toStdWString();
            auto source = zip_source_win32w(archive, nativePath.c_str(), 0, -1);
#else
            auto source = zip_source_file(archive, info.absoluteFilePath().toUtf8().constData(), 0, -1);
#endif
            if (!source) {
                ok = false;
                break;
            }
            if (zip_file_add(archive, relative.toUtf8().constData(), source, ZIP_FL_ENC_UTF_8) < 0) {
                zip_source_free(source);
                ok = false;
                break;
            }
            ++files;
        }
        if (!ok || !files || cancel->load()) {
            zip_discard(archive);
            return result;
        }
        if (zip_close(archive) != 0) {
            result.message =
                QObject::tr("Could not finalize the ZIP archive: %1").arg(QString::fromUtf8(zip_strerror(archive)));
            zip_discard(archive);
            return result;
        }
        if (cancel->load()) {
            return result;
        }
        emit verifying();
        if (!verifyArchive(tempPath) || cancel->load()) {
            return result;
        }
        // QFile::rename refuses to overwrite an existing completed file; same filesystem is atomic.
        if (!QFile::rename(tempPath, destination)) {
            return result;
        }
        result.ok = true;
        result.details = destination;
        result.message.clear();
        return result;
    }));
}

void ArchiveManager::copyArchive(const QString& source, const QString& destination)
{
    if (_worker.isRunning()) {
        return;
    }
    _cancel = std::make_shared<std::atomic_bool>(false);
    const auto cancel = _cancel;
    _worker.setFuture(QtConcurrent::run([source, destination, cancel] {
        OperationResult result;
        result.message =
            QObject::tr("Could not save the ZIP. The original archive and any existing destination remain available.");
        if (!verifyArchive(source) ||
            QFileInfo(source).absoluteFilePath() == QFileInfo(destination).absoluteFilePath()) {
            return result;
        }
        QFile input(source);
        QSaveFile output(destination);
        if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
            return result;
        }
        qint64 total = 0;
        while (!input.atEnd()) {
            if (cancel->load()) {
                return result;
            }
            const auto bytes = input.read(1024 * 1024);
            if (input.error() != QFile::NoError || output.write(bytes) != bytes.size()) {
                return result;
            }
            total += bytes.size();
        }
        if (total != input.size() || cancel->load() || !output.commit()) {
            return result;
        }
        result.ok = true;
        result.details = destination;
        result.message.clear();
        return result;
    }));
}
