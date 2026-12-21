#include "paint_warning_fixture.h"

#include "diagnostics/log.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("rejected border values: a bad borderRadius resets the corners and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderRadius":8})", R"({"borderRadius":"round"})");

        CHECK(n->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(n->paint.borderRadiusBR == doctest::Approx(0.0f));
        CHECK(f.log.contains("borderRadius: unsupported value"));
    }

    TEST_CASE("rejected border values: an empty borderRadius resets the corners without a warning") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderRadius":8})", R"({"borderRadius":""})");

        CHECK(n->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(f.log.all().empty());
    }

    TEST_CASE("rejected border values: a bad corner radius resets that corner") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderTopLeftRadius":8})", R"({"borderTopLeftRadius":"round"})");

        CHECK(n->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(f.log.contains("borderTopLeftRadius: unsupported value"));
    }

    TEST_CASE("rejected border values: a borderRadius in a unit other than px or % is rejected, not read as px") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderRadius":8})", R"({"borderRadius":"2em"})");

        CHECK(n->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(f.log.contains("borderRadius: unsupported value"));
    }

    TEST_CASE("rejected border values: a negative or fifth borderRadius rejects the whole value") {
        PaintWarningFixture f;
        const PrimitiveNode *negative = f.changed(R"({"borderRadius":8})", R"({"borderRadius":"4px -2px"})");
        const PrimitiveNode *fifth = f.changed(R"({"borderRadius":8})", R"({"borderRadius":"1px 2px 3px 4px 5px"})");

        CHECK(negative->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(fifth->paint.borderRadiusTL == doctest::Approx(0.0f));
        CHECK(f.log.contains("borderRadius: unsupported value"));
    }

    TEST_CASE("rejected border values: an elliptical borderRadius keeps the radii before the slash and warns") {
        diag::resetWarnOnce("border-radius-elliptic");
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"({"borderRadius":"10px 4px / 20px"})");

        CHECK(n->paint.borderRadiusTL == doctest::Approx(10.0f));
        CHECK(n->paint.borderRadiusTR == doctest::Approx(4.0f));
        CHECK(f.log.contains("elliptical border-radius"));
    }

    TEST_CASE("rejected border values: a percent borderRadius on an oblong box warns that corners stay circular") {
        diag::resetWarnOnce("border-radius-percent");
        PaintWarningFixture f;
        f.add(f.root, R"({"width":100,"height":40,"borderRadius":"50%"})");
        f.settle();

        CHECK(f.log.contains("percent border-radius"));
    }

    TEST_CASE("rejected border values: a bad borderStyle resets the sides and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderStyle":"dashed"})", R"({"borderStyle":"wavy"})");

        CHECK(n->paint.fx.borderStyle[0] == BorderStyle::Initial);
        CHECK(n->paint.fx.borderStyle[3] == BorderStyle::Initial);
        CHECK(f.log.contains("borderStyle: unsupported value"));
    }

    TEST_CASE("rejected border values: a bad border side style resets that side and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"borderTopStyle":"dashed"})", R"({"borderTopStyle":"wavy"})");

        CHECK(n->paint.fx.borderStyle[0] == BorderStyle::Initial);
        CHECK(f.log.contains("borderTopStyle: unsupported value"));
    }
}
