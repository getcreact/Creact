#include <doctest/doctest.h>

#include "compositing_fixtures.h"
#include "paint_key_fixture.h"

namespace creact::test {
    TEST_CASE("compositing: an outline is a ring outside the border box, following its radius") {
        NodeTree t;
        PrimitiveNode *n = t.make(PrimitiveType::Box, 10, 10, 100, 50);
        n->paint.outlineStyle = OutlineMode::Solid;
        n->paint.outlineWidth = 2.0f;
        n->paint.outlineOffset = 3.0f;
        n->paint.outlineColor = {1, 0, 0, 1};
        n->paint.outlineColorSet = true;
        n->paint.borderRadiusTL = 4.0f;

        DrawList list;
        list.build(n, nullResolver, nullptr, 1.0f);

        REQUIRE(list.boxes().size() == 1);
        const BoxInstance &ring = list.boxes()[0];
        CHECK(ring.x == doctest::Approx(5.0f));
        CHECK(ring.y == doctest::Approx(5.0f));
        CHECK(ring.w == doctest::Approx(110.0f));
        CHECK(ring.h == doctest::Approx(60.0f));
        CHECK(ring.borderWidth == doctest::Approx(2.0f));
        CHECK(ring.fillA == doctest::Approx(0.0f));
        CHECK(ring.bordR == doctest::Approx(1.0f));
        CHECK(ring.radTL == doctest::Approx(9.0f));
        CHECK(ring.radTR == doctest::Approx(0.0f));
    }

    TEST_CASE("compositing: the outline paints after the children, defaults to currentColor and honours none") {
        NodeTree t;
        PrimitiveNode *n = t.box(0, 0, 100, 50);
        n->paint.outlineStyle = OutlineMode::Solid;
        n->paint.textColor = {0, 0, 1, 1};
        t.box(10, 10, 10, 10, n, Color{0, 1, 0, 1});

        DrawList list;
        list.build(n, nullResolver, nullptr, 1.0f);
        REQUIRE(list.boxes().size() == 3);
        CHECK(list.boxes()[2].borderWidth == doctest::Approx(3.0f));
        CHECK(list.boxes()[2].bordB == doctest::Approx(1.0f));

        n->paint.outlineStyle = OutlineMode::None;
        list.build(n, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().size() == 2);
    }

    TEST_CASE("compositing: outline longhands and the shorthand set style, width and colour, currentColor unsets the colour and none turns it off") {
        PaintKeyFixture f;
        PrimitiveNode *n = f.with(
            R"({"outlineStyle":"solid","outlineWidth":2,"outlineColor":"#ff0000","outlineOffset":"3px"})");
        CHECK(n->paint.outlineStyle == OutlineMode::Solid);
        CHECK(n->paint.outlineWidth == doctest::Approx(2.0f));
        CHECK(n->paint.outlineOffset == doctest::Approx(3.0f));
        CHECK(n->paint.outlineColorSet);
        CHECK(n->paint.outlineColor.r == doctest::Approx(1.0f));

        PrimitiveNode *s = f.with(R"({"outline":"thick dashed #0000ff"})");
        CHECK(s->paint.outlineStyle == OutlineMode::Other);
        CHECK(s->paint.outlineWidth == doctest::Approx(5.0f));
        CHECK(s->paint.outlineColor.b == doctest::Approx(1.0f));

        PrimitiveNode *c = f.with(R"({"outlineStyle":"auto","outlineColor":"currentColor"})");
        CHECK(c->paint.outlineStyle == OutlineMode::Auto);
        CHECK_FALSE(c->paint.outlineColorSet);

        PrimitiveNode *none = f.with(R"({"outline":"none"})");
        CHECK(none->paint.outlineStyle == OutlineMode::None);
    }
}
