#include "FileHandler.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <limits>
#include <utility>

bool FileHandler::read(const QString &path, QByteArray &bytes, QString &error)
{
    error.clear();
    QFile file(path);
    if (!QFileInfo(path).isFile()) {
        error = QStringLiteral("Select an existing regular file.");
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }

    // Each byte needs a row index that fits in an int.
    const qint64 size = file.size();
    if (size < 0 || size > std::numeric_limits<int>::max()) {
        error = QStringLiteral("The file size is unknown or exceeds the table's row limit.");
        return false;
    }

    QByteArray loaded = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        error = file.errorString();
        return false;
    }
    if (loaded.size() != size || file.size() != size) {
        error = QStringLiteral("The file changed size or could not be read completely.");
        return false;
    }
    bytes = std::move(loaded);
    return true;
}

bool FileHandler::write(const QString &path, const QByteArray &bytes, QString &error)
{
    error.clear();
    QSaveFile file(path);
    // Fail safely if Qt cannot stage a replacement beside the original.
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}


