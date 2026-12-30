#include "InputValidator.h"


std::optional<Byte> InputValidator::parseByte(QStringView text, ByteFormat format)
{
    if (format == ByteFormat::Character) {
        // Accept a lone backslash before checking for escape sequences.
        if (text.size() == 1 && text[0] >= u' ' && text[0] <= u'~') {
            return static_cast<Byte>(text[0].unicode());
        }
        if (text.size() != 4 || !text.startsWith(u"\\x")) {
            return std::nullopt;
        }
        text = text.sliced(2);
        format = ByteFormat::Hex;
    }

    const bool binary = format == ByteFormat::Binary;
    if (text.size() != (binary ? 8 : 2)) {
        return std::nullopt;
    }

    const int base = binary ? 2 : 16;
    int value = 0;
    for (QChar ch : text) {
        int digit;
        if (ch >= u'0' && ch <= u'9') {
            digit = ch.unicode() - u'0';
        } else if (ch >= u'A' && ch <= u'F') {
            digit = ch.unicode() - u'A' + 10;
        } else if (ch >= u'a' && ch <= u'f') {
            digit = ch.unicode() - u'a' + 10;
        } else {
            return std::nullopt;
        }
        if (digit >= base) {
            return std::nullopt;
        }
        value = value * base + digit;
    }
    return static_cast<Byte>(value);
}
