#include "paint_draw_fixture.h"

#include "layout/paint/border_geometry.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>
#include <yoga/Yoga.h>

#include <cstdint>

namespace creact::test {
    namespace {
        constexpr uint32_t kSolidCode = 1;
        constexpr uint32_t kDashedCode = 2;
        constexpr uint32_t kDottedCode = 3;
        constexpr uint32_t kDoubleCode = 4;
        constexpr uint32_t kGrooveCode = 5;

        uint32_t packedSideStyle(const BoxInstance &border, int side) {
            return (uint32_t(border.gradDirX) >> (4 * side)) & 0xFu;
        }
    }

    TEST_CASE("paint borders: style none and hidden give a computed width of 0 in layout and paint") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(
            R"J({"width":100,"height":50,"borderWidth":4,"borderColor":"#ff0000","borderStyle":"none"})J");
        f.settle();
        CHECK(computedBorderWidth(n->paint, BorderSide::Top) == 0.0f);
        CHECK(YGNodeLayoutGetBorder(n->yoga, YGEdgeLeft) == 0.0f);
        CHECK(f.draw().boxes().empty());

        f.props(n, R"J({"borderStyle":"solid"})J");
        f.settle();
        CHECK(YGNodeLayoutGetBorder(n->yoga, YGEdgeLeft) == 4.0f);
        CHECK(computedBorderWidth(n->paint, BorderSide::Left) == 4.0f);

        f.props(n, R"J({"borderLeftStyle":"hidden"})J");
        f.settle();
        CHECK(YGNodeLayoutGetBorder(n->yoga, YGEdgeLeft) == 0.0f);
        CHECK(YGNodeLayoutGetBorder(n->yoga, YGEdgeTop) == 4.0f);
    }

    TEST_CASE("paint borders: a width without a declared style draws solid") {
        PaintDrawFixture f;
        f.box(R"J({"width":100,"height":50,"borderWidth":2,"borderColor":"#ff0000"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].borderWidth == 2.0f);
    }

    TEST_CASE("paint borders: dashed, dotted, double and per-side styles go to the styled border mode") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"width":100,"height":50,"borderWidth":3,"borderColor":"#00ff00",)J"
                                 R"J("borderStyle":"dashed dotted double groove","borderRadius":8})J");
        f.settle();
        CHECK(n->paint.fx.borderStyle[0] == BorderStyle::Dashed);
        CHECK(n->paint.fx.borderStyle[3] == BorderStyle::Groove);
        const DrawList list = f.draw();
        const BoxInstance *border = boxWithMode(list, kStyledBorderMode);
        REQUIRE(border);
        CHECK(packedSideStyle(*border, 0) == kDashedCode);
        CHECK(packedSideStyle(*border, 1) == kDottedCode);
        CHECK(packedSideStyle(*border, 2) == kDoubleCode);
        CHECK(packedSideStyle(*border, 3) == kGrooveCode);
        CHECK(border->gradStop0 == 3.0f);
        CHECK(border->radTL == 8.0f);
        CHECK(border->gradColor0[1] == doctest::Approx(1.0f));
    }

    TEST_CASE("paint borders: per-side widths and colours draw as one styled border, with radii") {
        PaintDrawFixture f;
        f.box(R"J({"width":100,"height":50,"borderTopWidth":4,"borderTopColor":"#ff0000","borderRadius":10})J");
        f.settle();
        const DrawList list = f.draw();
        const BoxInstance *border = boxWithMode(list, kStyledBorderMode);
        REQUIRE(border);
        CHECK(border->gradStop0 == 4.0f);
        CHECK(border->gradStop1 == 0.0f);
        CHECK(border->radBR == 10.0f);
        CHECK(packedSideStyle(*border, 0) == kSolidCode);
    }

    TEST_CASE("paint borders: a solid un-rounded bottom border draws as a thin rect, not a styled border") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"width":100,"height":50,"borderBottomWidth":1,"borderBottomColor":"#ff0000"})J");
        f.settle();
        const DrawList list = f.draw();
        CHECK_FALSE(boxWithMode(list, kStyledBorderMode));
        REQUIRE(list.boxes().size() == 1);
        const BoxInstance &edge = list.boxes()[0];
        CHECK(edge.y == doctest::Approx(n->layout.y + n->layout.h - 1.0f));
        CHECK(edge.w == doctest::Approx(100.0f));
        CHECK(edge.h == doctest::Approx(1.0f));
        CHECK(edge.fillR == doctest::Approx(1.0f));
    }

    TEST_CASE("paint borders: solid sides of different colours keep the styled border for their corner joins") {
        PaintDrawFixture f;
        f.box(R"J({"width":100,"height":50,"borderTopWidth":2,"borderTopColor":"#ff0000",)J"
              R"J("borderLeftWidth":2,"borderLeftColor":"#0000ff"})J");
        f.settle();
        CHECK(boxWithMode(f.draw(), kStyledBorderMode));
    }

    TEST_CASE("paint borders: dashed and dotted outlines use the styled border mode") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"width":100,"height":50,"outline":"2px dotted #0000ff","outlineOffset":3})J");
        f.settle();
        CHECK(n->paint.fx.outlineStyle == BorderStyle::Dotted);
        const DrawList list = f.draw();
        const BoxInstance *ring = boxWithMode(list, kStyledBorderMode);
        REQUIRE(ring);
        CHECK(ring->w == doctest::Approx(110.0f));
        CHECK(packedSideStyle(*ring, 0) == kDottedCode);
    }
}
