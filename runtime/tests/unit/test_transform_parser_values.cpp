#include <doctest/doctest.h>

#include "render/style/transform_parser.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace creact::test {
    namespace {
        bool approxEq(float a, float b, float eps = 1e-4f) {
            return std::fabs(a - b) <= eps;
        }
    }

    TEST_CASE("transform values: parsing stays inside a non-NUL-terminated buffer") {
        const char text[] = "translate(10px, 20px)";
        const size_t n = sizeof(text) - 1;
        const std::vector<char> buf(text, text + n);
        const std::optional<TransformMatrix2x3> m = parseTransform({buf.data(), n});
        REQUIRE(m);
        CHECK(approxEq(m->tx, 10.0f));
        CHECK(approxEq(m->ty, 20.0f));
    }

    TEST_CASE("transform values: a hex-float argument is rejected, not read as hex") {
        CHECK_FALSE(parseTransform("translateX(0x10px)"));
        CHECK_FALSE(parseTransform("scale(0x10)"));
    }

    TEST_CASE("transform values: exponent notation is accepted") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("translateX(1e2px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 100.0f));

        m = parseTransform("scale(2.5e0)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 2.5f));
        CHECK(approxEq(m->d, 2.5f));
    }

    TEST_CASE("transform values: angle units stay case-insensitive") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(90DEG)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 0.0f));
        CHECK(approxEq(m->b, 1.0f));
    }

    TEST_CASE("transform values: px is case-insensitive and mixes with bare numbers") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("translateY(8PX)");
        REQUIRE(m);
        CHECK(approxEq(m->ty, 8.0f));

        m = parseTransform("translate(3, 4px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 3.0f));
        CHECK(approxEq(m->ty, 4.0f));
    }

    TEST_CASE("transform values: length units it cannot resolve are rejected") {
        CHECK_FALSE(parseTransform("translateY(1rem)"));
        CHECK_FALSE(parseTransform("translateX(2em)"));
        CHECK_FALSE(parseTransform("translateX(10vw)"));
        CHECK_FALSE(parseTransform("translateY(10vh)"));
        CHECK_FALSE(parseTransform("translateX(12pt)"));
        CHECK_FALSE(parseTransform("translate(1rem, 2rem)"));
        CHECK_FALSE(parseTransform("translate(0, 1rem)"));
    }

    TEST_CASE("transform values: percentage translations scale with the element's own size") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("translateX(50%)");
        REQUIRE(m);
        CHECK_FALSE(m->isIdentity());
        CHECK(approxEq(m->tx, 0.0f));
        CHECK(approxEq(m->resolved(200.0f, 80.0f).tx, 100.0f));
        CHECK(approxEq(m->resolved(200.0f, 80.0f).ty, 0.0f));

        m = parseTransform("translateY(-25%)");
        REQUIRE(m);
        CHECK(approxEq(m->resolved(200.0f, 80.0f).ty, -20.0f));

        m = parseTransform("translate(50%, 25%)");
        REQUIRE(m);
        CHECK(approxEq(m->resolved(200.0f, 80.0f).tx, 100.0f));
        CHECK(approxEq(m->resolved(200.0f, 80.0f).ty, 20.0f));

        m = parseTransform("translate(10px, 25%)");
        REQUIRE(m);
        CHECK(approxEq(m->resolved(0.0f, 40.0f).tx, 10.0f));
        CHECK(approxEq(m->resolved(0.0f, 40.0f).ty, 10.0f));
    }

    TEST_CASE("transform values: a percentage translation follows the functions before it") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("rotate(90deg) translateX(50%)");
        REQUIRE(m);
        const TransformMatrix2x3 r = m->resolved(100.0f, 10.0f);
        CHECK(approxEq(r.tx, 0.0f));
        CHECK(approxEq(r.ty, 50.0f));

        m = parseTransform("scale(2) translate(-50%, -50%)");
        REQUIRE(m);
        CHECK(approxEq(m->resolved(40.0f, 20.0f).tx, -40.0f));
        CHECK(approxEq(m->resolved(40.0f, 20.0f).ty, -20.0f));
    }

    TEST_CASE("transform values: calc mixes a percentage and pixels in a translation") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("translateX(calc(50% + 10px))");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 10.0f));
        CHECK(approxEq(m->resolved(100.0f, 0.0f).tx, 60.0f));

        m = parseTransform("translate(calc(100% - 4px), 1px)");
        REQUIRE(m);
        CHECK(approxEq(m->resolved(20.0f, 0.0f).tx, 16.0f));
        CHECK(approxEq(m->resolved(20.0f, 0.0f).ty, 1.0f));
    }

    TEST_CASE("transform values: transforms differing only in their size share are not equal") {
        const std::optional<TransformMatrix2x3> a = parseTransform("translateX(50%)");
        REQUIRE(a);
        const std::optional<TransformMatrix2x3> b = parseTransform("translateX(25%)");
        REQUIRE(b);
        CHECK(*a != *b);
    }

    TEST_CASE("transform values: a rejected length fails the whole list") {
        CHECK_FALSE(parseTransform("rotate(45deg) translateX(1rem)"));
        CHECK_FALSE(parseTransform("translateX(1rem) rotate(45deg)"));
    }

    TEST_CASE("transform values: grad is an angle unit, and scale takes no length") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(200grad)");
        REQUIRE(m);
        CHECK(approxEq(m->a, -1.0f));

        CHECK_FALSE(parseTransform("scale(2px)"));
    }

    TEST_CASE("transform values: a translate beyond float range clamps instead of going infinite") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translateX(1e300px)");
        REQUIRE(m);

        CHECK(std::isfinite(m->tx));
    }
}
