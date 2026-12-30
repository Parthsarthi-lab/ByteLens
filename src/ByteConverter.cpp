#include "ByteConverter.h"

QString ByteConverter::formatByte(Byte byte, ByteFormat format)
{
    switch (format) {
    case ByteFormat::Hex:
        return QStringLiteral("%1").arg(int(byte), 2, 16, QChar('0')).toUpper();
    case ByteFormat::Binary:
        return QStringLiteral("%1").arg(int(byte), 8, 2, QChar('0'));
    case ByteFormat::Character:
        if (byte >= 0x20 && byte <= 0x7E) {
            return QString(QChar::fromLatin1(static_cast<char>(byte)));
        }
        return QStringLiteral("\\x") + formatByte(byte, ByteFormat::Hex);
    }
    return {};
}

QString ByteConverter::formatOffset(int offset)
{
    return QStringLiteral("%1").arg(offset, 8, 16, QChar('0')).toUpper();
}



