#include "paint_warning_fixture.h"

#include "render/primitive_node.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("rejected outline values: a bad outline shorthand resets every outline part") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"outline":"2px dashed #ff0000"})", R"({"outline":"2px wiggly"})");

        CHECK(n->paint.outlineStyle == creact::OutlineMode::None);
        CHECK(n->paint.fx.outlineStyle == BorderStyle::None);
        CHECK(n->paint.outlineWidth == doctest::Approx(3.0f));
        CHECK_FALSE(n->paint.outlineColorSet);
        CHECK(f.log.contains("outline: unsupported value"));
    }

    TEST_CASE("rejected outline values: a valid outline shorthand still sets every part") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"({"outline":"2px dashed #ff0000"})");

        CHECK(n->paint.outlineStyle == creact::OutlineMode::Other);
        CHECK(n->paint.fx.outlineStyle == BorderStyle::Dashed);
        CHECK(n->paint.outlineWidth == doctest::Approx(2.0f));
        CHECK(n->paint.outlineColorSet);
        CHECK(n->paint.outlineColor.r == doctest::Approx(1.0f));
        CHECK(f.log.all().empty());
    }

    TEST_CASE("rejected outline values: auto style, keyword width and px offset are valid longhands") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.with(R"({"outlineStyle":"auto","outlineWidth":"thin","outlineOffset":"2px"})");

        CHECK(n->paint.outlineStyle == creact::OutlineMode::Auto);
        CHECK(n->paint.fx.outlineStyle == BorderStyle::Solid);
        CHECK(n->paint.outlineWidth == doctest::Approx(1.0f));
        CHECK(n->paint.outlineOffset == doctest::Approx(2.0f));
        CHECK(f.log.all().empty());
    }

    TEST_CASE("rejected outline values: a negative outline width resets it and warns") {
        PaintWarningFixture f;
        const PrimitiveNode *n = f.changed(R"({"outlineWidth":6})", R"({"outlineWidth":"-2px"})");

        CHECK(n->paint.outlineWidth == doctest::Approx(3.0f));
        CHECK(f.log.contains("outlineWidth: unsupported value"));
    }

    TEST_CASE("rejected outline values: bad longhands reset to their initial values and warn") {
        PaintWarningFixture f;
        const PrimitiveNode *style = f.changed(R"({"outlineStyle":"dashed"})", R"({"outlineStyle":"wiggly"})");
        const PrimitiveNode *width = f.changed(R"({"outlineWidth":6})", R"({"outlineWidth":"fat"})");
        const PrimitiveNode *offset = f.changed(R"({"outlineOffset":4})", R"({"outlineOffset":"far"})");
        const PrimitiveNode *color = f.changed(R"({"outlineColor":"#ff0000"})", R"({"outlineColor":"nope"})");

        CHECK(style->paint.outlineStyle == creact::OutlineMode::None);
        CHECK(width->paint.outlineWidth == doctest::Approx(3.0f));
        CHECK(offset->paint.outlineOffset == doctest::Approx(0.0f));
        CHECK_FALSE(color->paint.outlineColorSet);
        CHECK(f.log.contains("outlineStyle: unsupported value"));
        CHECK(f.log.contains("outlineWidth: unsupported value"));
        CHECK(f.log.contains("outlineOffset: unsupported value"));
        CHECK(f.log.contains("outlineColor: unsupported value"));
    }
}
