#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "input/hit_test.h"
#include "input/node_coordinates.h"

namespace creact::test {
    TEST_CASE("compositing: hit testing undoes a rotated parent for its children") {
        NodeTree t;
        PrimitiveNode *parent = t.box(0, 0, 100, 100);
        setCssTransform(parent, "rotate(90deg)");
        PrimitiveNode *child = t.box(0, 0, 10, 10, parent);
        setCssTransform(child, "translateX(10px)");

        const HitResult hit = hitTestWithLocalPoint(parent, 95.0f, 15.0f);
        REQUIRE(hit.node == child);
        CHECK(hit.localX == doctest::Approx(5.0f));
        CHECK(hit.localY == doctest::Approx(5.0f));

        CHECK(hitTestWithLocalPoint(parent, 5.0f, 15.0f).node == parent);

        const Point2D local = localPoint(child, Point2D{95.0f, 15.0f});
        CHECK(local.x == doctest::Approx(5.0f));
        CHECK(local.y == doctest::Approx(5.0f));

        const Point2D screen = localToScreen(child, Point2D{5.0f, 5.0f});
        CHECK(screen.x == doctest::Approx(95.0f));
        CHECK(screen.y == doctest::Approx(15.0f));
    }

    TEST_CASE("compositing: hit testing follows a scaled parent and respects transformed clips") {
        NodeTree t;
        PrimitiveNode *parent = t.box(0, 0, 100, 100);
        parent->overflow = OverflowMode::Hidden;
        setCssTransform(parent, "scale(2)");
        PrimitiveNode *child = t.box(10, 10, 20, 20, parent);
        t.box(100, 0, 50, 50, parent);

        const HitResult hit = hitTestWithLocalPoint(parent, 0.0f, 0.0f);
        REQUIRE(hit.node == child);
        CHECK(hit.localX == doctest::Approx(15.0f));
        CHECK(hit.localY == doctest::Approx(15.0f));

        CHECK(hitTestWithLocalPoint(parent, 160.0f, 10.0f).node == nullptr);

        const ScreenRect r = screenBounds(child);
        CHECK(r.x == doctest::Approx(-30.0f));
        CHECK(r.w == doctest::Approx(40.0f));
    }

    TEST_CASE("compositing: rounded corners are not hittable and clip children's hit area") {
        NodeTree t;
        PrimitiveNode *card = t.box(0, 0, 100, 100);
        card->paint.borderRadiusTL = card->paint.borderRadiusTR = card->paint.borderRadiusBR =
            card->paint.borderRadiusBL = 40.0f;
        card->overflow = OverflowMode::Hidden;
        PrimitiveNode *fill = t.box(0, 0, 100, 100, card);

        CHECK(hitTest(card, 2.0f, 2.0f) == nullptr);
        CHECK(hitTest(card, 50.0f, 2.0f) == fill);
        CHECK(hitTest(card, 50.0f, 50.0f) == fill);
    }

    TEST_CASE("compositing: scroll inside a translated parent hit tests consistently with paint") {
        NodeTree t;
        PrimitiveNode *panel = t.box(0, 0, 200, 200);
        setCssTransform(panel, "translateX(50px)");
        PrimitiveNode *scroller = t.box(0, 0, 200, 100, panel);
        scroller->overflow = OverflowMode::Scroll;
        scroller->layout.scrollY = 40.0f;
        PrimitiveNode *item = t.box(0, 60, 200, 30, scroller);

        const HitResult hit = hitTestWithLocalPoint(panel, 60.0f, 25.0f);
        REQUIRE(hit.node == item);
        CHECK(hit.localX == doctest::Approx(10.0f));
        CHECK(hit.localY == doctest::Approx(5.0f));

        DrawList list;
        list.build(panel, nullResolver, nullptr, 1.0f);
        const BoxInstance &b = list.boxes().back();
        const Point2D p = screenPoint(b, b.x, b.y);
        CHECK(p.x == doctest::Approx(50.0f));
        CHECK(p.y == doctest::Approx(20.0f));
    }
}
