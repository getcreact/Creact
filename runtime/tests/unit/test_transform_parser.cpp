#include <doctest/doctest.h>

#include "render/style/transform_parser.h"

#include <cmath>
#include <optional>

namespace creact::test {
    namespace {
        bool approxEq(float a, float b, float eps = 1e-4f) {
            return std::fabs(a - b) <= eps;
        }
    }

    TEST_CASE("transform parser: empty, whitespace-only and none parse to the identity") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("");
        REQUIRE(m);
        CHECK(m->isIdentity());

        m = parseTransform("   \t\n  ");
        REQUIRE(m);
        CHECK(m->isIdentity());

        m = parseTransform("none");
        REQUIRE(m);
        CHECK(m->isIdentity());
    }

    TEST_CASE("transform parser: translateX moves only along x") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translateX(8px)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 1.0f));
        CHECK(approxEq(m->b, 0.0f));
        CHECK(approxEq(m->c, 0.0f));
        CHECK(approxEq(m->d, 1.0f));
        CHECK(approxEq(m->tx, 8.0f));
        CHECK(approxEq(m->ty, 0.0f));
    }

    TEST_CASE("transform parser: translateY moves only along y, negative values included") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translateY(-4px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 0.0f));
        CHECK(approxEq(m->ty, -4.0f));
    }

    TEST_CASE("transform parser: translate with two args sets x and y") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translate(10px, 20px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 10.0f));
        CHECK(approxEq(m->ty, 20.0f));
    }

    TEST_CASE("transform parser: translate with one arg defaults y to 0") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translate(7px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 7.0f));
        CHECK(approxEq(m->ty, 0.0f));
    }

    TEST_CASE("transform parser: translate accepts unitless numbers as pixels") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translate(5, 6)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 5.0f));
        CHECK(approxEq(m->ty, 6.0f));
    }

    TEST_CASE("transform parser: scale with one arg scales both axes") {
        const std::optional<TransformMatrix2x3> m = parseTransform("scale(1.5)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 1.5f));
        CHECK(approxEq(m->d, 1.5f));
        CHECK(approxEq(m->tx, 0.0f));
    }

    TEST_CASE("transform parser: scale with two args scales each axis on its own") {
        const std::optional<TransformMatrix2x3> m = parseTransform("scale(2, 0.5)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 2.0f));
        CHECK(approxEq(m->d, 0.5f));
    }

    TEST_CASE("transform parser: scaleX and scaleY scale only their own axis") {
        std::optional<TransformMatrix2x3> m;
        m = parseTransform("scaleX(3)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 3.0f));
        CHECK(approxEq(m->d, 1.0f));

        m = parseTransform("scaleY(0.25)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 1.0f));
        CHECK(approxEq(m->d, 0.25f));
    }

    TEST_CASE("transform parser: rotate(90deg) turns the x axis onto the y axis") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(90deg)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 0.0f));
        CHECK(approxEq(m->b, 1.0f));
        CHECK(approxEq(m->c, -1.0f));
        CHECK(approxEq(m->d, 0.0f));
    }

    TEST_CASE("transform parser: rotate(0.5turn) is 180 degrees") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(0.5turn)");
        REQUIRE(m);
        CHECK(approxEq(m->a, -1.0f));
        CHECK(approxEq(m->d, -1.0f));
        CHECK(approxEq(m->b, 0.0f));
        CHECK(approxEq(m->c, 0.0f));
    }

    TEST_CASE("transform parser: rotate reads rad as radians") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(3.14159265rad)");
        REQUIRE(m);
        CHECK(approxEq(m->a, -1.0f, 1e-3f));
        CHECK(approxEq(m->d, -1.0f, 1e-3f));
    }

    TEST_CASE("transform parser: rotate without unit is degrees") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(180)");
        REQUIRE(m);
        CHECK(approxEq(m->a, -1.0f));
        CHECK(approxEq(m->d, -1.0f));
    }

    TEST_CASE("transform parser: matrix() takes its six values in a, b, c, d, tx, ty order") {
        const std::optional<TransformMatrix2x3> m = parseTransform("matrix(1, 2, 3, 4, 5, 6)");
        REQUIRE(m);
        CHECK(approxEq(m->a, 1.0f));
        CHECK(approxEq(m->b, 2.0f));
        CHECK(approxEq(m->c, 3.0f));
        CHECK(approxEq(m->d, 4.0f));
        CHECK(approxEq(m->tx, 5.0f));
        CHECK(approxEq(m->ty, 6.0f));
    }

    TEST_CASE("transform parser: compound translate + rotate is evaluated left to right") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translateX(10px) rotate(90deg)");
        REQUIRE(m);
        const float x = 1.0f;
        const float y = 0.0f;
        CHECK(approxEq(m->a * x + m->c * y + m->tx, 10.0f));
        CHECK(approxEq(m->b * x + m->d * y + m->ty, 1.0f));
    }

    TEST_CASE("transform parser: compound rotate + translate moves along the rotated axis") {
        const std::optional<TransformMatrix2x3> m = parseTransform("rotate(90deg) translateX(10px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 0.0f));
        CHECK(approxEq(m->ty, 10.0f));
    }

    TEST_CASE("transform parser: compound scale + translate scales the later translation") {
        const std::optional<TransformMatrix2x3> m = parseTransform("scale(2) translate(5px, 0)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 10.0f));
        CHECK(approxEq(m->ty, 0.0f));
        CHECK(approxEq(m->a, 2.0f));
        CHECK(approxEq(m->d, 2.0f));
    }

    TEST_CASE("transform parser: functions separated by commas still compose") {
        const std::optional<TransformMatrix2x3> m = parseTransform("translateX(5px), translateY(7px)");
        REQUIRE(m);
        CHECK(approxEq(m->tx, 5.0f));
        CHECK(approxEq(m->ty, 7.0f));
    }

    TEST_CASE("transform parser: real 3D and unknown functions are rejected, skew is 2D and supported") {
        CHECK_FALSE(parseTransform("translate3d(1px, 2px, 3px)"));
        CHECK_FALSE(parseTransform("rotate3d(1, 0, 0, 90deg)"));
        CHECK_FALSE(parseTransform("skew(15deg) unknown(1)"));
        CHECK_FALSE(parseTransform("perspective(500px)"));
    }

    TEST_CASE("transform parser: unclosed, unspaced, empty or short function calls are rejected") {
        CHECK_FALSE(parseTransform("translateX("));
        CHECK_FALSE(parseTransform("translateX 8px"));
        CHECK_FALSE(parseTransform("rotate()"));
        CHECK_FALSE(parseTransform("matrix(1, 2, 3)"));
    }

    TEST_CASE("transform matrix: multiplying by the identity on either side leaves a matrix unchanged") {
        TransformMatrix2x3 x;
        x.a = 2;
        x.b = 3;
        x.c = 4;
        x.d = 5;
        x.tx = 6;
        x.ty = 7;
        const TransformMatrix2x3 identity = TransformMatrix2x3::identity();
        for (const TransformMatrix2x3 &r: {multiply(identity, x), multiply(x, identity)}) {
            CHECK(approxEq(r.a, x.a));
            CHECK(approxEq(r.b, x.b));
            CHECK(approxEq(r.c, x.c));
            CHECK(approxEq(r.d, x.d));
            CHECK(approxEq(r.tx, x.tx));
            CHECK(approxEq(r.ty, x.ty));
        }
    }
}
