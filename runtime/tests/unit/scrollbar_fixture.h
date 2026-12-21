#ifndef CREACT_TESTS_UNIT_SCROLLBAR_FIXTURE_H
#define CREACT_TESTS_UNIT_SCROLLBAR_FIXTURE_H

#include "layout_fixture.h"
#include "scroller_builders.h"
#include "text_draw_fixtures.h"

#include "layout/scrollbar.h"
#include "render/backend/draw/draw_list.h"

#include <vector>

namespace creact::test {
    inline constexpr const char *kOverflowingDown = R"({"height":400,"flexShrink":0})";
    inline constexpr const char *kOverflowingBothWays = R"({"width":450,"height":400,"flexShrink":0})";

    struct ScrollbarFixture {
        LayoutTree tree;
        creact::PrimitiveNode *scroller = nullptr;

        explicit ScrollbarFixture(const char *child = kOverflowingDown, const char *extra = nullptr) {
            scroller = tree.add(tree.root, kScroller);
            if (extra) tree.props(scroller, extra);

            tree.add(scroller, child);
            tree.settle();
        }

        void showBars(bool overlay = false) {
            scroller->scroll.editMotion().overlayScrollbars = overlay;
            scroller->scroll.editMotion().idleSeconds = 0.0f;
            for (int i = 0; i < 10; ++i) creact::tickScrollbar(scroller, 0.05f);
        }

        std::vector<creact::BoxInstance> draw() {
            creact::DrawList list;
            list.build(tree.root, nullResolver, nullptr, 1.0f);

            return list.boxes();
        }
    };
}

#endif
