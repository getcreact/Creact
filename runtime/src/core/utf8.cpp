#include "core/utf8.h"

#include <cstring>

namespace creact {
    namespace {
        bool isContinuation(char c) {
            return isUtf8Continuation(uint8_t(c));
        }

        bool isFourByteLead(unsigned char c) {
            return (c & 0xF8) == 0xF0;
        }

        int continuationCount(unsigned char lead) {
            if ((lead & 0xE0) == 0xC0) return 1;

            if ((lead & 0xF0) == 0xE0) return 2;

            if ((lead & 0xF8) == 0xF0) return 3;

            return 0;
        }

        uint32_t leadBits(unsigned char lead, int continuations) {
            static constexpr uint8_t kLeadMask[] = {0x7F, 0x1F, 0x0F, 0x07};

            return lead & kLeadMask[continuations];
        }

        bool isScalarValue(uint32_t cp, int continuations) {
            static constexpr uint32_t kShortestFor[] = {0x0, 0x80, 0x800, 0x10000};
            const bool surrogate = cp >= 0xD800 && cp <= 0xDFFF;

            return cp >= kShortestFor[continuations] && cp <= 0x10FFFF && !surrogate;
        }

        uint32_t continuationBits(unsigned char c) {
            return c & 0x3Fu;
        }

        char continuationByte(uint32_t bits) {
            return char(0x80 | (bits & 0x3F));
        }

        size_t codepointStartAtOrBefore(const char *text, size_t index) {
            while (index > 0 && isContinuation(text[index])) --index;

            return index;
        }
    }

    uint32_t decodeUtf8(const char *&cursor, const char *end) {
        if (cursor >= end) return 0;

        const auto lead = uint8_t(*cursor++);
        if (lead < 0x80) return lead;

        const int continuations = continuationCount(lead);
        if (continuations == 0 || end - cursor < continuations) return kReplacementCharacter;

        uint32_t cp = leadBits(lead, continuations);
        for (int i = 0; i < continuations; ++i) {
            if (!isContinuation(cursor[i])) return kReplacementCharacter;

            cp = (cp << 6) | continuationBits(uint8_t(cursor[i]));
        }

        if (!isScalarValue(cp, continuations)) return kReplacementCharacter;

        cursor += continuations;

        return cp;
    }

    void appendUtf8(std::string *out, uint32_t cp) {
        if (cp < 0x80) {
            out->push_back(char(cp));
        } else if (cp < 0x800) {
            out->push_back(char(0xC0 | (cp >> 6)));
            out->push_back(continuationByte(cp));
        } else if (cp < 0x10000) {
            out->push_back(char(0xE0 | (cp >> 12)));
            out->push_back(continuationByte(cp >> 6));
            out->push_back(continuationByte(cp));
        } else {
            out->push_back(char(0xF0 | (cp >> 18)));
            out->push_back(continuationByte(cp >> 12));
            out->push_back(continuationByte(cp >> 6));
            out->push_back(continuationByte(cp));
        }
    }

    size_t copyUtf8Truncated(char *dst, size_t capacity, const char *src) {
        if (capacity == 0) return 0;

        size_t length = src ? std::strlen(src) : 0;
        if (length >= capacity) length = codepointStartAtOrBefore(src, capacity - 1);

        if (length > 0) std::memcpy(dst, src, length);

        dst[length] = '\0';

        return length;
    }

    int32_t utf8ByteOffset(const char *text, int32_t codepoints) {
        int32_t offset = 0;
        for (int32_t seen = 0; text[offset]; ++offset) {
            if (isContinuation(text[offset])) continue;

            if (seen++ == codepoints) break;
        }

        return offset;
    }

    int32_t utf16UnitsBefore(const char *text, int32_t byteOffset) {
        int32_t units = 0;
        for (int32_t i = 0; i < byteOffset && text[i]; ++i) {
            const auto c = uint8_t(text[i]);
            if (isUtf8Continuation(c)) continue;

            units += isFourByteLead(c) ? 2 : 1;
        }

        return units;
    }
}
