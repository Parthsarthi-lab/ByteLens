#pragma once

#include "ByteModel.h"

class EditorController final
{
public:
    ByteModel &model() { return model_; }
    const QString &filePath() const { return filePath_; }

    bool openFile(const QString &path, QString &error);
    bool save(QString &error);
    bool saveAs(const QString &path, QString &error);

private:
    ByteModel model_;
    QString filePath_;
};
