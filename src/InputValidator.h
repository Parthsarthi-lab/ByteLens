#pragma once

#include "Byte.h"

#include <QStringView>
#include <optional>


class InputValidator final
{
public:
    static std::optional<Byte> parseByte(QStringView text, ByteFormat format);
};
