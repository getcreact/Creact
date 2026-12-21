#include <doctest/doctest.h>

#include "render/style/length_percentage.h"
#include "render/style/transform_parser.h"
#include "render/style/transform_properties.h"

#include <optional>
#include <string_view>

namespace creact::test {
    namespace {
        constexpr float kPi = 3.14159265358979f;

        TransformList list(const char *text) {
            const std::optional<TransformList> l = parseTransformList(text);
            REQUIRE_MESSAGE(l, text);

            return *l;
        }

        TransformMatrix2x3 parsedMatrix(const char *text) {
            const std::optional<TransformMatrix2x3> m = parseTransform(text);
            REQUIRE(m);

            return *m;
        }
    }

    TEST_CASE("transform list: 3D functions that stay flat parse as 2D ops, real 3D ones are rejected") {
        const TransformList l = list("translateX(10px) translate3d(1px, 2px, 0) scale3d(2, 3, 1) rotateZ(90deg) "
                                     "rotate3d(0, 0, 1, 45deg) translateZ(0) skewX(10deg) perspective(none)");
        REQUIRE(l.size() == 6);
        CHECK(l[0].op == TransformOp::Translate);
        CHECK(l[1].op == TransformOp::Translate);
        CHECK(l[1].y.px == doctest::Approx(2.0f));
        CHECK(l[2].op == TransformOp::Scale);
        CHECK(l[2].sy == doctest::Approx(3.0f));
        CHECK(l[3].op == TransformOp::Rotate);
        CHECK(l[4].angle == doctest::Approx(kPi / 4));
        CHECK(l[5].op == TransformOp::Skew);

        CHECK_FALSE(parseTransformList("translateZ(10px)"));
        CHECK_FALSE(parseTransformList("rotateX(30deg)"));
        CHECK(list("none").empty());
        const TransformList flat = list("matrix3d(1,0,0,0, 0,1,0,0, 0,0,1,0, 5,6,0,1)");
        REQUIRE(flat.size() == 1);
        CHECK(flat[0].matrix.tx == doctest::Approx(5.0f));
    }

    TEST_CASE("transform list: skew sets the shear terms and a scale percentage is a factor") {
        const TransformMatrix2x3 s = parsedMatrix("skew(45deg, 0deg)");
        CHECK(s.c == doctest::Approx(1.0f));
        CHECK(s.b == doctest::Approx(0.0f));
        CHECK(parsedMatrix("skewY(45deg)").b == doctest::Approx(1.0f));
        CHECK(parsedMatrix("scale(150%)").a == doctest::Approx(1.5f));
    }

    TEST_CASE("transform properties: translate, rotate, scale and transform-origin read their CSS forms and reject impossible ones") {
        const std::optional<TranslateProperty> translate = parseTranslateProperty("10px 50%");
        REQUIRE(translate);
        CHECK(translate->present);
        CHECK(translate->x.px == doctest::Approx(10.0f));
        CHECK(translate->y.percent == doctest::Approx(50.0f));
        const std::optional<TranslateProperty> noTranslate = parseTranslateProperty("none");
        REQUIRE(noTranslate);
        CHECK_FALSE(noTranslate->present);
        CHECK_FALSE(parseTranslateProperty("1px 2px 3px"));

        const auto radiansOf = [](std::string_view s) {
            return parseRotateProperty(s).value_or(RotateProperty{}).radians;
        };
        REQUIRE(parseRotateProperty("90deg"));
        CHECK(radiansOf("90deg") == doctest::Approx(kPi / 2));
        CHECK(radiansOf("z 0.5turn") == doctest::Approx(kPi));
        CHECK(radiansOf("0 0 -1 90deg") == doctest::Approx(-kPi / 2));
        CHECK_FALSE(parseRotateProperty("x 90deg"));

        const std::optional<ScaleProperty> uniform = parseScaleProperty("2");
        REQUIRE(uniform);
        CHECK(uniform->sy == doctest::Approx(2.0f));
        const std::optional<ScaleProperty> perAxis = parseScaleProperty("50% 3");
        REQUIRE(perAxis);
        CHECK(perAxis->sx == doctest::Approx(0.5f));
        CHECK(perAxis->sy == doctest::Approx(3.0f));

        const auto originOf = [](std::string_view s) {
            const std::optional<TransformOrigin> origin = parseTransformOrigin(s);
            REQUIRE(origin);

            return *origin;
        };
        CHECK(originOf("left top").x.percent == doctest::Approx(0.0f));
        CHECK(originOf("left top").y.percent == doctest::Approx(0.0f));
        CHECK(originOf("top right").x.percent == doctest::Approx(100.0f));
        CHECK(originOf("top right").y.percent == doctest::Approx(0.0f));
        CHECK(originOf("bottom").x.percent == doctest::Approx(50.0f));
        CHECK(originOf("bottom").y.percent == doctest::Approx(100.0f));
        CHECK(originOf("10px 20% 5px").x.px == doctest::Approx(10.0f));
        CHECK(originOf("10px 20% 5px").y.percent == doctest::Approx(20.0f));
        CHECK_FALSE(parseTransformOrigin("left right"));
    }

    TEST_CASE("transform properties: a transform-origin depth must be a length") {
        CHECK(parseTransformOrigin("left top 4px"));
        CHECK(parseTransformOrigin("left top 0"));
        CHECK_FALSE(parseTransformOrigin("left top bottom"));
        CHECK_FALSE(parseTransformOrigin("left top 10%"));
        CHECK_FALSE(parseTransformOrigin("left top junk"));
    }

    TEST_CASE("transform composition: individual properties apply as translate · rotate · scale · transform") {
        TransformParts p;
        p.hasTranslate = true;
        p.translateX = {0.0f, 10.0f};
        p.hasScale = true;
        p.scaleX = 2.0f;
        p.scaleY = 2.0f;
        p.transform = list("translateX(5px)");
        const TransformMatrix2x3 m = composeTransformParts(p);
        CHECK(m.a == doctest::Approx(2.0f));
        CHECK(m.tx == doctest::Approx(20.0f));
    }

    TEST_CASE("transform composition: transform-origin moves the pivot (renderer applies the matrix around the centre)") {
        TransformParts p;
        p.hasRotate = true;
        p.rotate = kPi / 2;
        p.originX = {0.0f, 0.0f};
        p.originY = {0.0f, 0.0f};
        const TransformMatrix2x3 m = composeTransformParts(p).resolved(100.0f, 40.0f);
        CHECK(m.tx == doctest::Approx(-70.0f));
        CHECK(m.ty == doctest::Approx(30.0f));

        TransformParts centre;
        centre.hasRotate = true;
        centre.rotate = kPi / 2;
        const TransformMatrix2x3 c = composeTransformParts(centre).resolved(100.0f, 40.0f);
        CHECK(c.tx == doctest::Approx(0.0f).epsilon(1e-4));
        CHECK(c.ty == doctest::Approx(0.0f).epsilon(1e-4));
    }

    TEST_CASE("transform composition: identity parts give an identity matrix whatever the origin") {
        TransformParts p;
        p.originX = {0.0f, 3.0f};
        CHECK(composeTransformParts(p).isIdentity());
    }
}
