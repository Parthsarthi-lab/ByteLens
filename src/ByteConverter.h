#pragma once

#include "Byte.h"

#include <QString>

class ByteConverter final
{
public:
    static QString formatByte(Byte byte, ByteFormat format);
    static QString formatOffset(int offset);
};



