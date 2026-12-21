#include <doctest/doctest.h>

#include "render/style/shadow_parser.h"

#include <string>

namespace creact::test {
    TEST_CASE("shadow parser: four lengths and a colour set offsets, blur and spread") {
        const ShadowSpec s = parseShadow("2px 4px 8px 1px #ff0000").value();
        CHECK(s.present);
        CHECK_FALSE(s.inset);
        CHECK(s.offsetX == doctest::Approx(2.0f));
        CHECK(s.offsetY == doctest::Approx(4.0f));
        CHECK(s.blur == doctest::Approx(8.0f));
        CHECK(s.spread == doctest::Approx(1.0f));
        CHECK(s.r == doctest::Approx(1.0f));
        CHECK(s.g == doctest::Approx(0.0f));
        CHECK(s.b == doctest::Approx(0.0f));
        CHECK(s.a == doctest::Approx(1.0f));
    }

    TEST_CASE("shadow parser: two lengths and a colour leave blur and spread at 0") {
        const ShadowSpec s = parseShadow("0 1px #ffffff").value();
        CHECK(s.offsetX == doctest::Approx(0.0f));
        CHECK(s.offsetY == doctest::Approx(1.0f));
        CHECK(s.blur == doctest::Approx(0.0f));
        CHECK(s.spread == doctest::Approx(0.0f));
    }

    TEST_CASE("shadow parser: three lengths and a colour set the blur and leave the spread at 0") {
        const ShadowSpec s = parseShadow("0 4px 24px #000000").value();
        CHECK(s.offsetX == doctest::Approx(0.0f));
        CHECK(s.offsetY == doctest::Approx(4.0f));
        CHECK(s.blur == doctest::Approx(24.0f));
        CHECK(s.spread == doctest::Approx(0.0f));
    }

    TEST_CASE("shadow parser: only two lengths defaults color to opaque black") {
        const ShadowSpec s = parseShadow("0 0").value();
        CHECK(s.present);
        CHECK(s.r == doctest::Approx(0.0f));
        CHECK(s.g == doctest::Approx(0.0f));
        CHECK(s.b == doctest::Approx(0.0f));
        CHECK(s.a == doctest::Approx(1.0f));
    }

    TEST_CASE("shadow parser: unit-less numbers treated as px") {
        const ShadowSpec s = parseShadow("2 4 8 0 #abcdef").value();
        CHECK(s.offsetX == doctest::Approx(2.0f));
        CHECK(s.offsetY == doctest::Approx(4.0f));
        CHECK(s.blur == doctest::Approx(8.0f));
    }

    TEST_CASE("shadow parser: negative offsets keep their sign") {
        const ShadowSpec s = parseShadow("-2px -4px 0 #fff").value();
        CHECK(s.offsetX == doctest::Approx(-2.0f));
        CHECK(s.offsetY == doctest::Approx(-4.0f));
    }

    TEST_CASE("shadow parser: color as #rrggbbaa premultiplies") {
        const ShadowSpec s = parseShadow("0 0 0 #ff000080").value();
        CHECK(s.a == doctest::Approx(0x80 / 255.0f));
        CHECK(s.r == doctest::Approx(1.0f * (0x80 / 255.0f)));
        CHECK(s.g == doctest::Approx(0.0f));
        CHECK(s.b == doctest::Approx(0.0f));
    }

    TEST_CASE("shadow parser: inset keyword sets the inset flag") {
        const ShadowSpec s = parseShadow("inset 0 1px #fff").value();
        CHECK(s.present);
        CHECK(s.inset);
    }

    TEST_CASE("shadow parser: a lone length, a lone colour or a bare word is rejected") {
        CHECK_FALSE(parseShadow("4px"));
        CHECK_FALSE(parseShadow("#000"));
        CHECK_FALSE(parseShadow("nope"));
    }

    TEST_CASE("shadow parser: an empty string is rejected") {
        CHECK_FALSE(parseShadow(""));
    }

    TEST_CASE("shadow parser: inset may follow the lengths and is case-insensitive") {
        const ShadowSpec s = parseShadow("1px 2px #fff INSET").value();
        CHECK(s.inset);
        CHECK(s.offsetY == doctest::Approx(2.0f));
    }

    TEST_CASE("shadow parser: a repeated inset keyword is rejected") {
        CHECK_FALSE(parseShadow("inset inset 1px 2px"));
    }

    TEST_CASE("shadow parser: a long numeric literal is not silently truncated") {
        std::string css(70, '0');
        css += "2px 4px #00ff00";
        const ShadowSpec s = parseShadow(css).value();
        CHECK(s.offsetX == doctest::Approx(2.0f));
        CHECK(s.offsetY == doctest::Approx(4.0f));
    }

    TEST_CASE("shadow parser: a hex-float offset is rejected, not read as hex or as its prefix") {
        CHECK_FALSE(parseShadow("0x10px 4px #ff0000"));
    }

    TEST_CASE("shadow parser: exponent notation is accepted in an offset") {
        const ShadowSpec s = parseShadow("2e1px 4px #ff0000").value();
        CHECK(s.offsetX == doctest::Approx(20.0f));
    }

    TEST_CASE("shadow parser: a calc() length with a percentage is rejected") {
        CHECK_FALSE(parseShadow("0 0 0 calc(50% + 1px) #000"));
    }

    TEST_CASE("shadow parser: a length in a unit other than px is rejected, not read as px") {
        CHECK_FALSE(parseShadow("0 .5rem 1rem #000"));
        CHECK_FALSE(parseShadow("0 2em #000"));
        CHECK_FALSE(parseShadow("0 4px#000"));
    }

    TEST_CASE("shadow parser: a negative blur is rejected") {
        CHECK_FALSE(parseShadow("0 2px -4px #000"));
        CHECK(parseShadow("0 2px 4px -1px #000"));
    }
}
