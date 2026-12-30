#include "EditorController.h"
#include "FileHandler.h"

#include <QFileInfo>
#include <utility>

bool EditorController::openFile(const QString &path, QString &error)
{
    QByteArray loaded;
    if (!FileHandler::read(path, loaded, error)) {
        return false;
    }

    filePath_ = QFileInfo(path).absoluteFilePath();
    model_.replaceBytes(std::move(loaded));
    return true;
}

bool EditorController::save(QString &error)
{
    return saveAs(filePath_, error);
}

bool EditorController::saveAs(const QString &path, QString &error)
{
    if (path.isEmpty()) {
        error = QStringLiteral("Select a destination file.");
        return false;
    }
    if (!FileHandler::write(path, model_.bytes(), error)) {
        return false;
    }

    filePath_ = QFileInfo(path).absoluteFilePath();
    model_.markSaved();
    return true;
}




