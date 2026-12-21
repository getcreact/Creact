#include <doctest/doctest.h>

#include "router_harness.h"

#include "input/router/context.h"
#include "input/router/hover.h"
#include "input/router/scroll.h"
#include "input/router/wheel.h"

namespace creact::test {
    namespace {
        constexpr const char *kScroller =
            R"({"position":"absolute","left":0,"top":0,"width":200,"height":100,"overflow":"scroll"})";
        constexpr const char *kInnerScroller =
            R"({"position":"absolute","left":0,"top":0,"width":200,"height":50,"overflow":"scroll"})";
        constexpr const char *kTallContent = R"({"position":"absolute","left":0,"top":0,"width":200,"height":1000})";
        constexpr const char *kShortContent = R"({"position":"absolute","left":0,"top":0,"width":200,"height":120})";

        struct NestedWheel {
            RouterHarness h;
            RouterContext ctx{h.js.get()};
            HoverTracker hover{ctx};
            WheelRouter wheel{ctx, hover};
            PrimitiveNode *outer = nullptr;
            PrimitiveNode *inner = nullptr;
            PrimitiveNode *innerContent = nullptr;

            NestedWheel() {
                ctx.root = h.tree.root;
                outer = h.tree.add(h.tree.root, kScroller);
                PrimitiveNode *outerContent = h.tree.add(outer, kTallContent);
                inner = h.tree.add(outerContent, kInnerScroller);
                innerContent = h.tree.add(inner, kShortContent);
                h.tree.settle();
            }

            bool scrollDown(float dy, double atMs) {
                const WheelInput precise{0.0f, dy, WheelDeltaMode::Pixel, true};

                return wheel.onWheel(Point2D{50.0f, 20.0f}, innerContent, precise, 0, atMs);
            }
        };
    }

    TEST_CASE("wheel router: a wheel stays latched on a scroller that reached its end") {
        NestedWheel n;
        n.inner->layout.scrollY = 60.0f;

        CHECK(n.scrollDown(30.0f, 10.0));
        CHECK(n.inner->layout.scrollY == doctest::Approx(70.0f));

        CHECK_FALSE(n.scrollDown(30.0f, 20.0));
        CHECK(n.outer->layout.scrollY == 0.0f);
    }

    TEST_CASE("wheel router: forgetting the latched scroller lets the next wheel chain to its ancestor") {
        NestedWheel n;
        n.inner->layout.scrollY = 60.0f;
        CHECK(n.scrollDown(30.0f, 10.0));

        n.wheel.forget(n.inner);

        CHECK(n.scrollDown(30.0f, 20.0));
        CHECK(n.outer->layout.scrollY == doctest::Approx(30.0f));
    }
}
