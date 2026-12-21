#include <doctest/doctest.h>

#include "top_layer_fixture.h"

#include "render/backend/draw/draw_list.h"

#include <cstddef>

namespace creact::test {
    TEST_CASE("top layer: paints after later siblings and after a higher zIndex sibling") {
        TopLayerTree t;
        PrimitiveNode *tl = t.box(t.root, 0.1f, 10, 10, 50, 50);
        t.box(t.root, 0.2f, 20, 20, 50, 50);
        PrimitiveNode *high = t.box(t.root, 0.3f, 30, 30, 50, 50);
        high->paint.zIndex = 5;
        promote(tl, 1);

        DrawList list;
        drawTree(list, t.root);
        const int a = boxByRed(list, 0.1f), b = boxByRed(list, 0.2f), c = boxByRed(list, 0.3f);
        REQUIRE(a >= 0);
        REQUIRE(b >= 0);
        CHECK(b < c);
        CHECK(c < a);

        demote(tl);
        drawTree(list, t.root);
        REQUIRE(boxByRed(list, 0.1f) >= 0);
        CHECK(boxByRed(list, 0.1f) < boxByRed(list, 0.2f));
    }

    TEST_CASE("top layer: ignores ancestor clips and opacity, keeps ancestor scroll") {
        TopLayerTree t;
        PrimitiveNode *clip = t.box(t.root, 0.5f, 0, 0, 100, 100);
        clip->overflow = OverflowMode::Hidden;
        clip->paint.opacity = 0.5f;
        PrimitiveNode *scroller = t.make(clip, 0, 0, 100, 100);
        scroller->overflow = OverflowMode::Scroll;
        scroller->layout.scrollY = 40.0f;
        PrimitiveNode *tl = t.box(scroller, 0.1f, 150, 200, 80, 30);
        PrimitiveNode *inner = t.box(tl, 0.2f, 160, 210, 20, 10);
        inner->paint.zIndex = 2;
        promote(tl, 1);

        DrawList list;
        drawTree(list, t.root);
        const int i = boxByRed(list, 0.1f);
        REQUIRE(i >= 0);
        const BoxInstance &b = list.boxes()[size_t(i)];
        CHECK(clipDepthOf(list, i) == 0);
        CHECK(b.fillA == doctest::Approx(1.0f));
        CHECK(b.x == doctest::Approx(150.0f));
        CHECK(b.y == doctest::Approx(160.0f));
        const int j = boxByRed(list, 0.2f);
        REQUIRE(j > i);
        CHECK(list.boxes()[size_t(j)].y == doctest::Approx(170.0f));
    }

    TEST_CASE("top layer: still paints when its ancestors are skipped (opacity 0, culled clip)") {
        TopLayerTree t;
        PrimitiveNode *hidden = t.box(t.root, 0.5f, 0, 0, 100, 100);
        hidden->paint.opacity = 0.0f;
        PrimitiveNode *a = t.box(hidden, 0.1f, 10, 10, 20, 20);
        PrimitiveNode *offscreen = t.box(t.root, 0.6f, 1000, 1000, 100, 100);
        offscreen->overflow = OverflowMode::Hidden;
        PrimitiveNode *b = t.box(offscreen, 0.2f, 50, 50, 20, 20);
        promote(a, 1);
        promote(b, 2);

        DrawList list;
        list.setViewport(400, 300);
        drawTree(list, t.root);
        CHECK(boxByRed(list, 0.5f) < 0);
        CHECK(boxByRed(list, 0.6f) < 0);
        REQUIRE(boxByRed(list, 0.1f) >= 0);
        CHECK(boxByRed(list, 0.1f) < boxByRed(list, 0.2f));
    }

    TEST_CASE("top layer: nested top-layer nodes are their own entries in global order") {
        TopLayerTree t;
        PrimitiveNode *dialog = t.box(t.root, 0.1f, 0, 0, 200, 200);
        PrimitiveNode *popup = t.box(dialog, 0.2f, 10, 10, 50, 50);
        t.box(dialog, 0.3f, 20, 20, 50, 50);
        PrimitiveNode *tooltip = t.box(t.root, 0.4f, 30, 30, 50, 50);
        PrimitiveNode *later = t.box(t.root, 0.5f, 40, 40, 50, 50);
        promote(dialog, 1, true);
        promote(popup, 3);
        promote(tooltip, 2);
        promote(later, 4);

        DrawList list;
        drawTree(list, t.root);
        const int d = boxByRed(list, 0.1f), p = boxByRed(list, 0.2f), child = boxByRed(list, 0.3f);
        const int tip = boxByRed(list, 0.4f), last = boxByRed(list, 0.5f);
        REQUIRE(d >= 0);
        CHECK(d < child);
        CHECK(child < tip);
        CHECK(tip < p);
        CHECK(p < last);
    }

    TEST_CASE("paint order: children of display: contents stack by z-index with their grandparent's children") {
        TopLayerTree t;
        PrimitiveNode *contents = t.make(t.root, 0, 0, 0, 0);
        contents->layoutSpec.display = DisplayMode::Contents;
        PrimitiveNode *raised = t.box(contents, 0.1f, 10, 10, 50, 50);
        raised->paint.zIndex = 1;
        t.box(t.root, 0.2f, 20, 20, 50, 50);

        DrawList list;
        drawTree(list, t.root);
        REQUIRE(boxByRed(list, 0.1f) >= 0);
        CHECK(boxByRed(list, 0.2f) < boxByRed(list, 0.1f));

        contents->paint.fx.visibility = Visibility::Hidden;
        drawTree(list, t.root);
        CHECK(boxByRed(list, 0.1f) < 0);
        CHECK(boxByRed(list, 0.2f) >= 0);
    }
}
