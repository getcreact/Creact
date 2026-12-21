#include <doctest/doctest.h>

#include "core/utf8.h"

#include <algorithm>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<uint32_t> decodeAll(const std::string &bytes) {
            std::vector<uint32_t> out;
            const char *cursor = bytes.data();
            const char *end = cursor + bytes.size();
            while (cursor < end) out.push_back(decodeUtf8(cursor, end));

            return out;
        }
    }

    TEST_CASE("utf8: well-formed sequences of every length decode") {
        CHECK(decodeAll("A\xC3\xBC\xE5\xAD\x97\xF0\x9F\x98\x80") == std::vector<uint32_t>{0x41, 0xFC, 0x5B57, 0x1F600});
    }

    TEST_CASE("utf8: a lead byte followed by a non-continuation byte does not swallow it") {
        CHECK(decodeAll("\xC3"
                        "A") == std::vector<uint32_t>{kReplacementCharacter, 0x41});
        CHECK(decodeAll("\xE5\xAD"
                        "B") == std::vector<uint32_t>{kReplacementCharacter, kReplacementCharacter, 0x42});
    }

    TEST_CASE("utf8: overlong encodings decode as replacement characters") {
        const std::vector<uint32_t> decoded = decodeAll("\xC0\xAF");

        REQUIRE_FALSE(decoded.empty());
        CHECK(decoded.front() == kReplacementCharacter);
        CHECK(std::find(decoded.begin(), decoded.end(), uint32_t('/')) == decoded.end());
    }

    TEST_CASE("utf8: encoded surrogates and code points past U+10FFFF decode as replacement characters") {
        const std::vector<uint32_t> surrogate = decodeAll("\xED\xA0\x80");
        const std::vector<uint32_t> tooLarge = decodeAll("\xF4\x90\x80\x80");

        CHECK(std::find(surrogate.begin(), surrogate.end(), uint32_t(0xD800)) == surrogate.end());
        CHECK(std::find(tooLarge.begin(), tooLarge.end(), uint32_t(0x110000)) == tooLarge.end());
    }

    TEST_CASE("utf8: a truncated sequence at the end decodes as one replacement character per byte") {
        CHECK(decodeAll("A\xE5\xAD") == std::vector<uint32_t>{0x41, kReplacementCharacter, kReplacementCharacter});
    }

    TEST_CASE("utf8: a byte that cannot lead a sequence counts as one UTF-16 unit") {
        CHECK(utf16UnitsBefore("\xF8\x41", 2) == 2);
        CHECK(utf16UnitsBefore("\xF0\x9F\x98\x80\x41", 5) == 3);
    }
}
