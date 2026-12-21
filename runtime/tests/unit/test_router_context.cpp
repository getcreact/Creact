#include "router_harness.h"

#include "input/router/context.h"
#include "input/router/event_json.h"

namespace creact::test {
    namespace {
        struct ContextTree {
            RouterHarness h;
            RouterContext ctx{h.js.get()};
            PrimitiveNode *outer = nullptr;
            PrimitiveNode *middle = nullptr;
            PrimitiveNode *inner = nullptr;

            ContextTree() {
                outer = h.tree.add(h.tree.root);
                middle = h.tree.add(outer);
                inner = h.tree.add(middle);
                ctx.root = h.tree.root;
            }

            bool reached(const PrimitiveNode *node) const { return h.saw(node->handle, "select"); }
        };
    }

    TEST_CASE("router context: propagate stops the path at a destroyed ancestor instead of walking through it") {
        ContextTree t;
        t.ctx.enterDispatch();
        t.ctx.noteDestroyed(t.middle);

        t.ctx.propagate(t.inner, selectJson(0, 0));

        CHECK(t.reached(t.inner));
        CHECK_FALSE(t.reached(t.middle));
        CHECK_FALSE(t.reached(t.outer));
        t.ctx.leaveDispatch();
    }

    TEST_CASE("router context: propagate drops excluded ancestors but keeps the target") {
        ContextTree t;
        const NodePath exclude{t.inner, t.outer, t.h.tree.root};

        t.ctx.propagate(t.inner, selectJson(0, 0), &exclude);

        CHECK(t.reached(t.inner));
        CHECK(t.reached(t.middle));
        CHECK_FALSE(t.reached(t.outer));
        CHECK_FALSE(t.reached(t.h.tree.root));
    }

    TEST_CASE("router context: propagate sends nothing for a dead target") {
        ContextTree t;
        t.ctx.enterDispatch();
        t.ctx.noteDestroyed(t.inner);

        CHECK_FALSE(t.ctx.propagate(t.inner, selectJson(0, 0)).stopped);
        t.ctx.leaveDispatch();

        CHECK_FALSE(t.h.sawAnything(t.inner->handle));
    }

    TEST_CASE("router context: the path of a node lists the alive nodes from a leaf up to the root") {
        ContextTree t;

        CHECK(t.ctx.pathOf(t.inner) == NodePath{t.inner, t.middle, t.outer, t.h.tree.root});
        CHECK(t.ctx.pathOf(nullptr).empty());
    }

    TEST_CASE("router context: convention getters fall back without conventions or for unset fields") {
        RouterContext ctx(nullptr);

        CHECK(ctx.doubleClickMs() == 500.0);
        CHECK(ctx.doubleClickDistance() == 4.0f);
        CHECK(ctx.touchSlop() == 8.0f);
        CHECK(ctx.longPressMs() == 500.0);

        PlatformConventions conventions;
        conventions.doubleClickMs = 300;
        conventions.touchSlopPx = 12.0f;
        ctx.conventions = &conventions;

        CHECK(ctx.doubleClickMs() == 300.0);
        CHECK(ctx.doubleClickDistance() == 4.0f);
        CHECK(ctx.touchSlop() == 12.0f);
        CHECK(ctx.longPressMs() == 500.0);
    }

    TEST_CASE("router context: router time is the runtime's performance.now timeline") {
        RouterHarness h;
        RouterContext ctx(h.js.get());

        const double before = h.js->nowMs();
        const double now = ctx.nowMs();
        const double after = h.js->nowMs();

        CHECK(before <= now);
        CHECK(now <= after);
        CHECK(ctx.timeOrNow(0.0) >= now);
        CHECK(ctx.timeOrNow(42.0) == 42.0);
    }

    TEST_CASE("router context: event time anchors the first shell timestamp to now and keeps later spacing exact") {
        RouterHarness h;
        RouterContext ctx(h.js.get());

        const double before = h.js->nowMs();
        const double first = ctx.eventTimeMs(5'000'000'000ull);
        const double after = h.js->nowMs();
        const double later = ctx.eventTimeMs(5'250'000'000ull);

        constexpr double kRoundingMs = 1.0e-6;
        CHECK(first >= before - kRoundingMs);
        CHECK(first <= after + kRoundingMs);
        CHECK(later - first == doctest::Approx(250.0));
        CHECK(ctx.eventTimeMs(0) >= after);
    }
}
