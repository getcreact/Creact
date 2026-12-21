#include <doctest/doctest.h>

#include "compositing_fixtures.h"

#include "render/backend/draw/draw_list.h"

#include <algorithm>

namespace creact::test {
    namespace {
        struct ClipNesting {
            bool balanced = true;
            int deepest = 0;
        };

        ClipNesting clipNestingOf(const DrawList &list) {
            ClipNesting nesting;
            int depth = 0;
            for (const DrawCmd &c: list.commands()) {
                if (c.kind == DrawKind::BeginClip) depth++;
                if (c.kind == DrawKind::EndClip) depth--;

                nesting.balanced = nesting.balanced && depth >= 0;
                nesting.deepest = std::max(nesting.deepest, depth);
            }
            nesting.balanced = nesting.balanced && depth == 0;

            return nesting;
        }

        DrawList drawn(PrimitiveNode *root) {
            DrawList list;
            list.build(root, nullResolver, nullptr, 1.0f);

            return list;
        }
    }

    TEST_CASE("draw list clips: overflow hidden brackets its children with a clip pair") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 200, 200);
        root->overflow = OverflowMode::Hidden;
        t.box(4, 4, 10, 10, root);

        const DrawList list = drawn(root);

        CHECK(countKind(list, DrawKind::BeginClip) == 1);
        CHECK(countKind(list, DrawKind::EndClip) == 1);
        const ClipNesting nesting = clipNestingOf(list);
        CHECK(nesting.balanced);
        CHECK(nesting.deepest == 1);

        const DrawCmd *clip = firstOfKind(list, DrawKind::BeginClip);
        REQUIRE(clip);
        CHECK(clip->clip.x == doctest::Approx(0.0f));
        CHECK(clip->clip.y == doctest::Approx(0.0f));
        CHECK(clip->clip.w == doctest::Approx(200.0f));
        CHECK(clip->clip.h == doctest::Approx(200.0f));
    }

    TEST_CASE("draw list clips: nested clips stay balanced") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 200, 200);
        root->overflow = OverflowMode::Hidden;
        PrimitiveNode *mid = t.box(10, 10, 100, 100, root);
        mid->overflow = OverflowMode::Hidden;
        t.box(20, 20, 10, 10, mid);

        const DrawList list = drawn(root);

        CHECK(countKind(list, DrawKind::BeginClip) == 2);
        CHECK(countKind(list, DrawKind::EndClip) == 2);
        const ClipNesting nesting = clipNestingOf(list);
        CHECK(nesting.balanced);
        CHECK(nesting.deepest == 2);
    }

    TEST_CASE("draw list clips: a child outside its clip rect is culled") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 50, 50);
        root->overflow = OverflowMode::Hidden;
        t.box(500, 500, 10, 10, root);

        CHECK(drawn(root).boxes().size() == 1);
    }

    TEST_CASE("draw list clips: a zero-height clipping node hides its children") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 200, 200);
        PrimitiveNode *collapsed = t.make(PrimitiveType::Box, 0, 0, 100, 0, root);
        collapsed->overflow = OverflowMode::Hidden;
        t.box(0, 0, 50, 50, collapsed);

        CHECK(drawn(root).boxes().size() == 1);
    }

    TEST_CASE("draw list clips: a culled parent still draws a child that lands inside the clip") {
        NodeTree t;
        PrimitiveNode *root = t.box(0, 0, 100, 100);
        root->overflow = OverflowMode::Hidden;
        PrimitiveNode *offscreen = t.box(500, 500, 10, 10, root);
        t.box(10, 10, 10, 10, offscreen);

        const DrawList list = drawn(root);

        REQUIRE(list.boxes().size() == 2);
        CHECK(list.boxes()[1].x == doctest::Approx(10.0f));
    }
}
