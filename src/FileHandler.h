#pragma once

#include <QByteArray>
#include <QString>

class FileHandler final
{
public:
    static bool read(const QString &path, QByteArray &bytes, QString &error);
    static bool write(const QString &path, const QByteArray &bytes, QString &error);
};


