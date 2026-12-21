#include <doctest/doctest.h>

#include "render/style/color.h"

namespace creact::test {
    namespace {
        void checkChannels(const Color &c, float r, float g, float b, float a) {
            CHECK(c.r == doctest::Approx(r));
            CHECK(c.g == doctest::Approx(g));
            CHECK(c.b == doctest::Approx(b));
            CHECK(c.a == doctest::Approx(a));
        }
    }

    TEST_CASE("css color: #rrggbb reads three channels and is opaque") {
        checkChannels(Color::parseCSS("#3b82f6").value(), 0x3b / 255.0f, 0x82 / 255.0f, 0xf6 / 255.0f, 1.0f);
    }

    TEST_CASE("css color: #rrggbbaa reads the last pair as alpha") {
        checkChannels(Color::parseCSS("#11223344").value(), 0x11 / 255.0f, 0x22 / 255.0f, 0x33 / 255.0f, 0x44 / 255.0f);
    }

    TEST_CASE("css color: #rgb doubles each digit and is opaque") {
        checkChannels(Color::parseCSS("#abc").value(), 0xaa / 255.0f, 0xbb / 255.0f, 0xcc / 255.0f, 1.0f);
    }

    TEST_CASE("css color: #rgba doubles each digit, alpha included") {
        checkChannels(Color::parseCSS("#abc8").value(), 0xaa / 255.0f, 0xbb / 255.0f, 0xcc / 255.0f, 0x88 / 255.0f);
        CHECK(Color::parseCSS("#0000").value().a == doctest::Approx(0.0f));
    }

    TEST_CASE("css color: hex lengths CSS does not define and non-hex digits are rejected") {
        CHECK_FALSE(Color::parseCSS("#12345"));
        CHECK_FALSE(Color::parseCSS("#1234567"));
        CHECK_FALSE(Color::parseCSS("#12g4"));
        CHECK_FALSE(Color::parseCSS("#xx"));
    }

    TEST_CASE("css color: rgb and rgba read 0-255 channels and a 0-1 alpha") {
        checkChannels(Color::parseCSS("rgb(255, 0, 51)").value(), 1.0f, 0.0f, 0.2f, 1.0f);
        checkChannels(Color::parseCSS("rgba(0, 255, 0, 0.5)").value(), 0.0f, 1.0f, 0.0f, 0.5f);
    }

    TEST_CASE("css color: rgba() without an alpha is opaque") {
        CHECK(Color::parseCSS("rgba(255, 0, 0)") == Color{1, 0, 0, 1});
        CHECK(Color::parseCSS("rgba(0 0 255)") == Color{0, 0, 1, 1});
    }

    TEST_CASE("css color: rgb() reads commas, spaces, a slash alpha and percentages") {
        CHECK(Color::parseCSS("rgb(255, 0, 0)") == Color{1, 0, 0, 1});
        CHECK(Color::parseCSS("rgb(255 0 0 / 50%)") == Color{1, 0, 0, 0.5f});
        CHECK(Color::parseCSS("RGBA(0, 0, 0, 0.25)") == Color{0, 0, 0, 0.25f});
        CHECK(Color::parseCSS("rgb(100% 0% 0%)") == Color{1, 0, 0, 1});
    }

    TEST_CASE("css color: rgb() channels out of range are clamped") {
        CHECK(Color::parseCSS("rgb(300, -20, 0, 2)") == Color{1, 0, 0, 1});
    }

    TEST_CASE("css color: rgb() with text after the closing parenthesis is rejected") {
        CHECK_FALSE(Color::parseCSS("rgb(1, 2, 3) red"));
        CHECK_FALSE(Color::parseCSS("rgb(1, 2, 3)x"));
    }

    TEST_CASE("css color: rgb() with missing or extra channels is rejected") {
        CHECK_FALSE(Color::parseCSS("rgb(1, 2)"));
        CHECK_FALSE(Color::parseCSS("rgb(1, 2, 3, 4, 5)"));
        CHECK_FALSE(Color::parseCSS("rgb()"));
        CHECK_FALSE(Color::parseCSS("rgb(1, 2, 3"));
    }

    TEST_CASE("css color: color names are matched without regard to case and only as a whole word") {
        checkChannels(Color::parseCSS("Red").value(), 1.0f, 0.0f, 0.0f, 1.0f);
        CHECK(Color::parseCSS("RebeccaPurple") == Color::fromHex(0x663399FFu));
        CHECK(Color::parseCSS("transparent") == creact::kTransparent);
        CHECK_FALSE(Color::parseCSS("red blue"));
    }

    TEST_CASE("css color: surrounding whitespace, tabs included, is ignored") {
        CHECK(Color::parseCSS("\t#abc\t") == Color::parseCSS("#abc"));
        CHECK(Color::parseCSS(" red\n") == Color::parseCSS("red"));
    }

    TEST_CASE("css color: junk text and empty text are rejected") {
        CHECK_FALSE(Color::parseCSS("not a color"));
        CHECK_FALSE(Color::parseCSS(""));
    }

    TEST_CASE("css color: text on a light background is dark and on a dark one light") {
        CHECK(creact::textColorOn(Color{1, 1, 1, 1}) == Color{0, 0, 0, 1});
        CHECK(creact::textColorOn(Color{0, 0, 0, 1}) == Color{1, 1, 1, 1});
    }
}
