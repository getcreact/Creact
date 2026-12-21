#include <doctest/doctest.h>

#include "render/style/animation/transform_interpolation.h"
#include "render/style/transform_parser.h"
#include "render/style/transform_properties.h"

#include <cmath>
#include <optional>

namespace creact::test {
    namespace {
        constexpr float kPi = 3.14159265358979f;

        TransformList list(const char *text) {
            const std::optional<TransformList> l = parseTransformList(text);
            REQUIRE_MESSAGE(l, text);

            return *l;
        }

        TransformMatrix2x3 matrixAt(const char *from, const char *to, float t) {
            return transformListMatrix(interpolateTransformLists(list(from), list(to), t));
        }

        TransformMatrix2x3 parsedMatrix(const char *text) {
            const std::optional<TransformMatrix2x3> m = parseTransform(text);
            REQUIRE(m);

            return *m;
        }

        void checkClose(const TransformMatrix2x3 &a, const TransformMatrix2x3 &b) {
            CHECK(a.a == doctest::Approx(b.a).epsilon(1e-4));
            CHECK(a.b == doctest::Approx(b.b).epsilon(1e-4));
            CHECK(a.c == doctest::Approx(b.c).epsilon(1e-4));
            CHECK(a.d == doctest::Approx(b.d).epsilon(1e-4));
            CHECK(a.tx == doctest::Approx(b.tx).epsilon(1e-4));
            CHECK(a.ty == doctest::Approx(b.ty).epsilon(1e-4));
        }
    }

    TEST_CASE("interpolation: matching functions interpolate argument-wise") {
        const TransformList mid = interpolateTransformLists(list("rotate(0deg) translateX(0px)"),
                                                            list("rotate(360deg) translateX(100px)"), 0.5f);
        REQUIRE(mid.size() == 2);
        CHECK(mid[0].angle == doctest::Approx(kPi));
        CHECK(mid[1].x.px == doctest::Approx(50.0f));
    }

    TEST_CASE("interpolation: none and shorter lists are padded with identity functions") {
        const TransformList fromNone = interpolateTransformLists({}, list("translateX(-100%)"), 0.25f);
        REQUIRE(fromNone.size() == 1);
        CHECK(fromNone[0].x.percent == doctest::Approx(-25.0f));

        const TransformList shorter = interpolateTransformLists(list("scale(2)"), list("scale(4) rotate(90deg)"), 0.5f);
        REQUIRE(shorter.size() == 2);
        CHECK(shorter[0].sx == doctest::Approx(3.0f));
        CHECK(shorter[1].angle == doctest::Approx(kPi / 4));
    }

    TEST_CASE("interpolation: mismatched functions switch to decomposed matrices from the mismatch on") {
        const TransformMatrix2x3 m = matrixAt("rotate(90deg)", "scale(2)", 0.5f);
        checkClose(m, parsedMatrix("rotate(45deg) scale(1.5)"));

        const TransformList l = interpolateTransformLists(list("translateX(10px) rotate(90deg)"),
                                                          list("translateX(30px) scale(2)"), 0.5f);
        REQUIRE(l.size() == 2);
        CHECK(l[0].op == TransformOp::Translate);
        CHECK(l[0].x.px == doctest::Approx(20.0f));
        CHECK(l[1].op == TransformOp::Matrix);
    }

    TEST_CASE("interpolation: decomposition round-trips and keeps size-relative translation") {
        const TransformMatrix2x3 src = parsedMatrix("translate(5px, -3px) rotate(30deg) skewX(10deg) scale(2, 0.5)");
        const std::optional<DecomposedTransform> d = decomposeTransform(src);
        REQUIRE(d);
        checkClose(recomposeTransform(*d), src);

        const TransformMatrix2x3 pct = parsedMatrix("translateX(-100%) rotate(10deg)");
        const TransformMatrix2x3 mid = interpolateMatrices(pct, parsedMatrix("scale(1)"), 0.5f);
        CHECK(mid.txPerWidth == doctest::Approx(-0.5f));

        const TransformMatrix2x3 flip = interpolateMatrices(parsedMatrix("scale(-1, 1)"), parsedMatrix("scale(1, -1)"),
                                                            0.5f);
        CHECK(std::fabs(flip.a * flip.d - flip.b * flip.c) == doctest::Approx(1.0f));
    }

    TEST_CASE("interpolation: decomposition keeps each translation part and rejects singular matrices") {
        const std::optional<DecomposedTransform> d = decomposeTransform(parsedMatrix("translate(-50%, 7px) scale(2)"));
        REQUIRE(d);
        CHECK(d->translate.x == doctest::Approx(0.0f));
        CHECK(d->translate.y == doctest::Approx(7.0f));
        CHECK(d->translate.xPerWidth == doctest::Approx(-0.5f));
        CHECK(d->translate.yPerHeight == doctest::Approx(0.0f));
        CHECK(d->scaleX == doctest::Approx(2.0f));

        CHECK_FALSE(decomposeTransform(parsedMatrix("matrix(0, 0, 0, 0, 0, 0)")));
    }

    TEST_CASE("interpolation: singular matrices switch discretely at 50%") {
        const TransformMatrix2x3 a = parsedMatrix("matrix(0, 0, 0, 0, 0, 0)");
        const TransformMatrix2x3 b = parsedMatrix("matrix(1, 0, 0, 1, 10, 0)");
        CHECK(interpolateMatrices(a, b, 0.4f) == a);
        CHECK(interpolateMatrices(a, b, 0.6f) == b);
    }
}
