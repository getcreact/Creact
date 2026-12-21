#include <doctest/doctest.h>

#include "layout/text_case.h"

#include <cstdint>
#include <string>

namespace creact::test {
    using namespace creact::text_case;

    namespace {
        std::string upperUtf8(uint32_t cp) {
            std::string out;
            appendUpper(cp, out);

            return out;
        }

        bool roundTripIsExpectedToDiffer(uint32_t cp) {
            switch (cp) {
                case 0x00B5:
                case 0x0130:
                case 0x0131:
                case 0x017F:
                case 0x01C5:
                case 0x01C8:
                case 0x01CB:
                case 0x01F2:
                case 0x03C2:
                case 0x1E9E: return true;
                default: return false;
            }
        }
    }

    TEST_CASE("text case: ascii and latin-1 letters change case, digits, math signs and sharp s keep theirs") {
        CHECK(toUpper('a') == 'A');
        CHECK(toLower('Z') == 'z');
        CHECK(toUpper('1') == '1');
        CHECK(toUpper(0x00E9) == 0x00C9);
        CHECK(toLower(0x00C9) == 0x00E9);
        CHECK(toUpper(0x00F7) == 0x00F7);
        CHECK(toLower(0x00D7) == 0x00D7);
        CHECK(toUpper(0x00FF) == 0x0178);
        CHECK(toLower(0x0178) == 0x00FF);
        CHECK(toUpper(0x00B5) == 0x039C);
        CHECK(toUpper(0x00DF) == 0x00DF);
    }

    TEST_CASE("text case: latin extended case pairs map whether the uppercase code point is even or odd") {
        CHECK(toUpper(0x0101) == 0x0100);
        CHECK(toLower(0x0100) == 0x0101);
        CHECK(toUpper(0x013A) == 0x0139);
        CHECK(toLower(0x0139) == 0x013A);
        CHECK(toUpper(0x017E) == 0x017D);
        CHECK(toLower(0x017D) == 0x017E);
        CHECK(toUpper(0x0219) == 0x0218);
        CHECK(toUpper(0x01CE) == 0x01CD);
        CHECK(toLower(0x01CD) == 0x01CE);
        CHECK(toUpper(0x1EA1) == 0x1EA0);
        CHECK(toLower(0x1EF8) == 0x1EF9);
        CHECK(toLower(0x1E9E) == 0x00DF);
        CHECK(toUpper(0x0138) == 0x0138);
        CHECK(toUpper(0x0149) == 0x0149);
    }

    TEST_CASE("text case: dotless i, dotted capital I and long s map to ascii, titlecase digraphs map to upper and lower forms") {
        CHECK(toUpper(0x0131) == 'I');
        CHECK(toLower(0x0130) == 'i');
        CHECK(toUpper(0x017F) == 'S');
        CHECK(toUpper(0x01C5) == 0x01C4);
        CHECK(toUpper(0x01C6) == 0x01C4);
        CHECK(toLower(0x01C4) == 0x01C6);
        CHECK(toLower(0x01C5) == 0x01C6);
        CHECK(toUpper(0x01F3) == 0x01F1);
    }

    TEST_CASE("text case: greek, cyrillic and armenian letters change case, accented and final forms included, CJK and emoji keep theirs") {
        CHECK(toUpper(0x03C3) == 0x03A3);
        CHECK(toUpper(0x03C2) == 0x03A3);
        CHECK(toLower(0x03A3) == 0x03C3);
        CHECK(toUpper(0x03AC) == 0x0386);
        CHECK(toUpper(0x03AF) == 0x038A);
        CHECK(toUpper(0x03CA) == 0x03AA);
        CHECK(toLower(0x03AB) == 0x03CB);
        CHECK(toUpper(0x03CE) == 0x038F);
        CHECK(toLower(0x038E) == 0x03CD);
        CHECK(toUpper(0x0436) == 0x0416);
        CHECK(toUpper(0x0451) == 0x0401);
        CHECK(toLower(0x0401) == 0x0451);
        CHECK(toUpper(0x0463) == 0x0462);
        CHECK(toUpper(0x04C2) == 0x04C1);
        CHECK(toLower(0x04C0) == 0x04CF);
        CHECK(toUpper(0x0561) == 0x0531);
        CHECK(toLower(0x0556) == 0x0586);
        CHECK(toUpper(0x4E00) == 0x4E00);
        CHECK(toLower(0x1F600) == 0x1F600);
    }

    TEST_CASE("text case: lowercase then uppercase round trips except for the known one way mappings") {
        for (uint32_t cp = 0; cp < 0x1F00; ++cp) {
            if (roundTripIsExpectedToDiffer(cp)) continue;

            const uint32_t upper = toUpper(cp);
            if (upper != cp) CHECK(toLower(upper) == cp);

            const uint32_t lower = toLower(cp);
            if (lower != cp) CHECK(toUpper(lower) == cp);
        }
    }

    TEST_CASE("text case: appendUpper writes utf-8 and expands sharp s") {
        CHECK(upperUtf8('a') == "A");
        CHECK(upperUtf8(0x00DF) == "SS");
        CHECK(upperUtf8(0x00E9) == "\xC3\x89");
        CHECK(upperUtf8(0x4E00) == "\xE4\xB8\x80");
    }
}
