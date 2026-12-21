#include "paint_draw_fixture.h"

#include "input/hit_test.h"
#include "render/backend/draw/draw_list.h"
#include "render/paint_queries.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("paint visibility: a hidden box is not painted and not hit, a visible child still is") {
        PaintDrawFixture f;
        PrimitiveNode *parent = f.box(
            R"J({"width":200,"height":100,"backgroundColor":"#ff0000","visibility":"hidden"})J");
        PrimitiveNode *child = f.box(R"J({"width":50,"height":50,"backgroundColor":"#00ff00"})J", parent);
        PrimitiveNode *shown = f.box(R"J({"width":50,"height":30,"backgroundColor":"#0000ff","visibility":"visible"})J",
                                     parent);
        f.settle();
        CHECK(visibilityHidden(*child));
        CHECK_FALSE(visibilityHidden(*shown));
        const DrawList list = f.draw();
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].fillB == doctest::Approx(1.0f));

        const float px = parent->layout.x;
        const float py = parent->layout.y;
        CHECK(hitTest(f.root, px + child->layout.x + 5.0f, py + child->layout.y + 5.0f) != child);
        CHECK(hitTest(f.root, px + 150.0f, py + 90.0f) != parent);
        CHECK(hitTest(f.root, px + shown->layout.x + 5.0f, py + shown->layout.y + 5.0f) == shown);
    }

    TEST_CASE("paint visibility: collapse hides a box like hidden") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(R"J({"width":20,"height":20,"backgroundColor":"#ff0000","visibility":"collapse"})J");
        f.settle();
        CHECK(visibilityHidden(*n));
        CHECK(f.draw().boxes().empty());
    }
}
