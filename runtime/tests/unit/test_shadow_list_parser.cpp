#include <doctest/doctest.h>

#include "engine_test_support.h"

#include "render/style/shadow_parser.h"

namespace creact::test {
    TEST_CASE("shadow list parser: comma-separated layers are read in order") {
        ShadowSpec out[3];
        const size_t n = parseShadowList("0 1px 0 #fff, 0 4px 8px rgba(0,0,0,0.4)", out);
        CHECK(n == 2);
        CHECK(out[0].present);
        CHECK(out[0].offsetX == doctest::Approx(0.0f));
        CHECK(out[0].offsetY == doctest::Approx(1.0f));
        CHECK(out[1].offsetY == doctest::Approx(4.0f));
        CHECK(out[1].blur == doctest::Approx(8.0f));
    }

    TEST_CASE("shadow list parser: layers past the output capacity are dropped") {
        ShadowSpec out[2];
        const size_t n = parseShadowList("0 1px #fff, 0 2px #aaa, 0 3px #555", out);
        REQUIRE(n == 2);
        CHECK(out[0].offsetY == doctest::Approx(1.0f));
        CHECK(out[1].offsetY == doctest::Approx(2.0f));
    }

    TEST_CASE("shadow list parser: inset shadows are kept and flagged") {
        ShadowSpec out[2];
        const size_t n = parseShadowList("inset 0 1px #fff, 0 2px #aaa", out);
        CHECK(n == 2);
        CHECK(out[0].inset);
        CHECK(out[1].offsetY == doctest::Approx(2.0f));
        CHECK_FALSE(out[1].inset);
    }

    TEST_CASE("shadow list parser: more shadows than fit warns once") {
        const LogCapture log;
        ShadowSpec out[2];
        const size_t n = parseShadowList("0 1px #fff, 0 2px #aaa, 0 3px #555, 0 4px #000", out);

        CHECK(n == 2);
        CHECK(log.count("more than 2 shadows") == 1);
    }

    TEST_CASE("shadow list parser: a list that exactly fits does not warn") {
        const LogCapture log;
        ShadowSpec out[2];
        const size_t n = parseShadowList("0 1px #fff, 0 2px #aaa", out);

        CHECK(n == 2);
        CHECK(log.all().empty());
    }

    TEST_CASE("shadow list parser: a leading empty segment is skipped, not mis-tokenised") {
        ShadowSpec list[4];
        const size_t n = parseShadowList(", 2px 4px #ff0000", list);
        REQUIRE(n == 1);
        CHECK(list[0].offsetX == doctest::Approx(2.0f));
        CHECK(list[0].offsetY == doctest::Approx(4.0f));
    }

    TEST_CASE("shadow list parser: Tailwind v3 shadow-md ring-2 parses every layer without warnings") {
        const LogCapture log;
        ShadowSpec out[4];
        const size_t n = parseShadowList("0 0 0 0px #ffffff, 0 0 0 calc(2px + 0px) #3b82f680, "
                                         "0 4px 6px -1px #0000001a, 0 2px 4px -2px #0000001a",
                                         out);

        CHECK(n == 4);
        CHECK(out[1].spread == doctest::Approx(2.0f));
        CHECK(out[1].a == doctest::Approx(0x80 / 255.0f));
        CHECK(out[3].spread == doctest::Approx(-2.0f));
        CHECK(log.all().empty());
    }

    TEST_CASE("shadow list parser: transparent #rgba placeholder layers parse without warnings") {
        const LogCapture log;
        ShadowSpec out[3];
        const size_t n = parseShadowList("0 0 #0000, 0 0 #0000, 0 4px 6px -1px #0000001a", out);

        CHECK(n == 3);
        CHECK(out[0].a == doctest::Approx(0.0f));
        CHECK(log.all().empty());
    }

    TEST_CASE("shadow list parser: none is an empty list and does not warn") {
        const LogCapture log;
        ShadowSpec out[2];

        CHECK(parseShadowList("none", out) == 0);
        CHECK(parseShadowList(" NONE ", out) == 0);
        CHECK(log.all().empty());
    }
}
