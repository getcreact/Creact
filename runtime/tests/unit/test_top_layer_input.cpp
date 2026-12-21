#include <doctest/doctest.h>

#include "top_layer_fixture.h"

#include "input/hit_test.h"
#include "input/node_coordinates.h"
#include "input/router/focus_order.h"
#include "render/backend/draw/draw_list.h"

namespace creact::test {
    TEST_CASE("top layer: hit tests before the tree, highest first") {
        TopLayerTree t;
        PrimitiveNode *tl = t.box(t.root, 0.1f, 0, 0, 100, 100);
        PrimitiveNode *high = t.box(t.root, 0.2f, 0, 0, 100, 100);
        high->paint.zIndex = 50;
        CHECK(hitTest(t.root, 50, 50) == high);

        promote(tl, 1);
        CHECK(hitTest(t.root, 50, 50) == tl);

        PrimitiveNode *below = t.box(t.root, 0.3f, 50, 50, 100, 100);
        PrimitiveNode *above = t.box(tl, 0.4f, 60, 60, 20, 20);
        promote(below, 2);
        promote(above, 3);
        CHECK(hitTest(t.root, 70, 70) == above);
        CHECK(hitTest(t.root, 55, 55) == below);
        CHECK(hitTest(t.root, 10, 10) == tl);
        CHECK(hitTest(t.root, 120, 120) == below);
        CHECK(hitTest(t.root, 300, 10) == t.root);

        demote(tl);
        demote(below);
        demote(above);
        CHECK(hitTest(t.root, 50, 50) == high);
    }

    TEST_CASE("top layer: hit testing ignores ancestor clips and applies ancestor scroll") {
        TopLayerTree t;
        PrimitiveNode *scroller = t.make(t.root, 0, 0, 100, 100);
        scroller->overflow = OverflowMode::Scroll;
        scroller->layout.scrollY = 40.0f;
        PrimitiveNode *tl = t.box(scroller, 0.1f, 150, 200, 80, 30);
        promote(tl, 1);

        const HitResult hit = hitTestWithLocalPoint(t.root, 160, 170);
        CHECK(hit.node == tl);
        CHECK(hit.localX == doctest::Approx(10.0f));
        CHECK(hit.localY == doctest::Approx(10.0f));
        CHECK(hitTest(t.root, 160, 210) == t.root);

        const Point2D local = localPoint(tl, Point2D{160, 170});
        CHECK(local.x == doctest::Approx(10.0f));
        CHECK(local.y == doctest::Approx(10.0f));
    }

    TEST_CASE("top layer: a modal makes everything beneath it inert") {
        TopLayerTree t;
        PrimitiveNode *button = t.box(t.root, 0.1f, 0, 0, 50, 50);
        PrimitiveNode *tooltip = t.box(t.root, 0.2f, 300, 0, 50, 50);
        PrimitiveNode *dialog = t.box(t.root, 0.3f, 100, 100, 100, 100);
        PrimitiveNode *inside = t.box(dialog, 0.4f, 110, 110, 20, 20);
        PrimitiveNode *popup = t.box(dialog, 0.5f, 150, 180, 80, 80);
        promote(tooltip, 1);
        promote(dialog, 2, true);
        promote(popup, 3);

        CHECK(hitTest(t.root, 120, 120) == inside);
        CHECK(hitTest(t.root, 220, 250) == popup);
        CHECK(hitTest(t.root, 10, 10) == dialog);
        CHECK(hitTest(t.root, 310, 10) == dialog);

        const HitResult backdrop = hitTestWithLocalPoint(t.root, 10, 20);
        CHECK(backdrop.node == dialog);
        CHECK(backdrop.localX == doctest::Approx(-90.0f));
        CHECK(backdrop.localY == doctest::Approx(-80.0f));

        applyTopLayerKey(*dialog, "__crModal", PropValue{false});
        CHECK(hitTest(t.root, 10, 10) == button);
        CHECK(hitTest(t.root, 310, 10) == tooltip);
    }

    TEST_CASE("top layer: a destroyed top-layer node leaves nothing behind") {
        TopLayerTree t;
        PrimitiveNode *under = t.box(t.root, 0.1f, 0, 0, 100, 100);
        PrimitiveNode *dialog = t.box(t.root, 0.2f, 0, 0, 100, 100);
        t.box(dialog, 0.3f, 10, 10, 10, 10);
        promote(dialog, 1, true);

        DrawList list;
        drawTree(list, t.root);
        CHECK(hitTest(t.root, 200, 200) == dialog);

        t.destroy(dialog);
        drawTree(list, t.root);
        CHECK(boxByRed(list, 0.2f) < 0);
        CHECK(boxByRed(list, 0.1f) >= 0);
        CHECK(hitTest(t.root, 50, 50) == under);
        CHECK(hitTest(t.root, 200, 200) == t.root);
        CHECK(focusScopeOf(t.root).modal == nullptr);
    }

    TEST_CASE("top layer: Tab stays inside the topmost modal and the layers above it") {
        TopLayerTree t;
        PrimitiveNode *a = t.field(t.root, 0, 0);
        PrimitiveNode *dialog = t.make(t.root, 0, 100, 300, 100);
        PrimitiveNode *d1 = t.field(dialog, 0, 110);
        PrimitiveNode *d2 = t.field(dialog, 0, 140);
        PrimitiveNode *b = t.field(t.root, 0, 250);
        PrimitiveNode *popup = t.make(t.root, 200, 0, 100, 50);
        PrimitiveNode *p = t.field(popup, 200, 10);

        CHECK(nextInTabOrder(t.root, a, false) == d1);

        promote(dialog, 1, true);
        CHECK(nextInTabOrder(t.root, d1, false) == d2);
        CHECK(nextInTabOrder(t.root, d2, false) == d1);
        CHECK(nextInTabOrder(t.root, d1, true) == d2);
        CHECK(nextInTabOrder(t.root, a, false) == d1);
        CHECK(nextInTabOrder(t.root, nullptr, false) == d1);

        promote(popup, 2);
        CHECK(nextInTabOrder(t.root, d2, false) == p);
        CHECK(nextInTabOrder(t.root, p, false) == d1);

        applyTopLayerKey(*dialog, "__crModal", PropValue{false});
        CHECK(nextInTabOrder(t.root, d2, false) == b);
    }

    TEST_CASE("top layer: a top-layer field outside a clipping ancestor stays focusable") {
        TopLayerTree t;
        PrimitiveNode *clip = t.make(t.root, 0, 0, 50, 50);
        clip->overflow = OverflowMode::Hidden;
        PrimitiveNode *f = t.field(clip, 200, 200);
        CHECK(nextInTabOrder(t.root, nullptr, false) == nullptr);

        promote(f, 1);
        CHECK(nextInTabOrder(t.root, nullptr, false) == f);
    }

    TEST_CASE("top layer: the focus scope holds the modal, layers nested in it and layers above it") {
        TopLayerTree t;
        PrimitiveNode *outside = t.field(t.root, 0, 0);
        PrimitiveNode *below = t.make(t.root, 0, 30, 100, 30);
        PrimitiveNode *inBelow = t.field(below, 0, 30);
        PrimitiveNode *dialog = t.make(t.root, 0, 100, 300, 100);
        PrimitiveNode *nested = t.make(dialog, 0, 110, 100, 30);
        PrimitiveNode *inNested = t.field(nested, 0, 110);
        PrimitiveNode *above = t.make(t.root, 200, 0, 100, 50);
        PrimitiveNode *inAbove = t.field(above, 200, 10);
        promote(below, 1);
        promote(dialog, 2, true);
        promote(nested, 1);
        promote(above, 3);

        const FocusScope scope = focusScopeOf(t.root);
        REQUIRE(scope.modal == dialog);
        CHECK(scope.contains(inAbove));
        CHECK(scope.contains(inNested));
        CHECK_FALSE(scope.contains(inBelow));
        CHECK_FALSE(scope.contains(outside));
        CHECK_FALSE(scope.contains(nullptr));
        CHECK(FocusScope{}.contains(nullptr));
    }
}
