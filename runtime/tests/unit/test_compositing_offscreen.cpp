#include <doctest/doctest.h>

#include "compositing_fixtures.h"

namespace creact::test {
    TEST_CASE("compositing: a degenerate transform hides the subtree") {
        NodeTree t;
        PrimitiveNode *n = t.box(0, 0, 10, 10);
        t.box(0, 0, 5, 5, n);
        setCssTransform(n, "scale(0)");
        DrawList list;
        list.build(n, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().empty());
    }

    TEST_CASE("compositing: culling uses transformed bounds") {
        NodeTree t;
        PrimitiveNode *clip = t.box(0, 0, 100, 100);
        clip->overflow = OverflowMode::Hidden;
        PrimitiveNode *away = t.box(10, 10, 20, 20, clip);
        setCssTransform(away, "translateX(500px)");
        PrimitiveNode *back = t.box(510, 10, 20, 20, clip);
        setCssTransform(back, "translateX(-500px)");

        DrawList list;
        list.build(clip, nullResolver, nullptr, 1.0f);

        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[1].x == doctest::Approx(510.0f));
        CHECK(list.boxes()[1].tfmTx == doctest::Approx(-500.0f));
    }

    TEST_CASE("compositing: a drawer translated fully off the viewport costs nothing") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *drawer = t.box(0, 0, 250, 300, root);
        drawer->overflow = OverflowMode::Hidden;
        for (int i = 0; i < 5; ++i) t.box(10, 10 + 40.0f * float(i), 200, 30, drawer, Color{0, 1, 0, 1});

        DrawList list;
        list.setViewport(400, 300);
        setCssTransform(drawer, "translateX(-100%)");
        list.build(root, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().empty());
        CHECK(list.commands().empty());

        setCssTransform(drawer, "translateX(-50%)");
        list.build(root, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().size() == 6);
    }

    TEST_CASE("compositing: a child overflowing an offscreen parent still paints, hidden with it") {
        NodeTree t;
        PrimitiveNode *root = t.make(PrimitiveType::Box, 0, 0, 400, 300);
        PrimitiveNode *offscreen = t.box(0, 400, 100, 20, root);
        t.box(10, 100, 30, 30, offscreen, Color{0, 0, 1, 1});

        DrawList list;
        list.setViewport(400, 300);
        list.build(root, nullResolver, nullptr, 1.0f);
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].y == doctest::Approx(100.0f));

        offscreen->paint.fx.visibility = Visibility::Hidden;
        list.build(root, nullResolver, nullptr, 1.0f);
        CHECK(list.boxes().empty());
    }
}
