#ifndef CREACT_CORE_UTF8_H
#define CREACT_CORE_UTF8_H

#include <cstddef>
#include <cstdint>
#include <string>

namespace creact {
    constexpr uint32_t kReplacementCharacter = 0xFFFD;

    inline bool isUtf8Continuation(unsigned char c) {
        return (c & 0xC0) == 0x80;
    }

    inline int utf16Length(uint32_t cp) {
        return cp > 0xFFFF ? 2 : 1;
    }

    uint32_t decodeUtf8(const char *&cursor, const char *end);

    void appendUtf8(std::string *out, uint32_t cp);

    size_t copyUtf8Truncated(char *dst, size_t capacity, const char *src);

    int32_t utf8ByteOffset(const char *text, int32_t codepoints);

    int32_t utf16UnitsBefore(const char *text, int32_t byteOffset);
}

#endif
