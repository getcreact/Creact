#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "scroller_builders.h"

#include "input/router.h"
#include "input/router/scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include <cstdint>

namespace creact::test {
    namespace {
        constexpr const char *kRowOnlyX =
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflow":"scroll","overflowX":"auto","overflowY":"hidden"})";

        creact_event wheel(float x, float y, float dx, float dy, uint16_t modifiers = 0) {
            creact_event e{};
            e.type = CREACT_EVENT_SCROLL;
            e.data.scroll.x = x;
            e.data.scroll.y = y;
            e.data.scroll.delta_x = dx;
            e.data.scroll.delta_y = dy;
            e.data.scroll.modifiers = modifiers;

            return e;
        }

        struct WheelFixture {
            LayoutTree tree;
            InputRouter router{nullptr};

            WheelFixture() { router.setTreeRoot(tree.root); }

            PrimitiveNode *row(PrimitiveNode *parent, const char *json, int columns = 3) {
                PrimitiveNode *r = tree.add(parent, json);
                addChildren(tree, r, kColumn, columns);

                return r;
            }

            bool send(const creact_event &e) { return router.handleEvent(e, 400, 300, 400, 300); }
        };
    }

    TEST_CASE("scroll route: overscroll behavior on one axis keeps that axis from the ancestor on a diagonal") {
        LayoutTree t;
        auto *outer = t.add(t.root, R"({"width":200,"height":200,"overflow":"scroll"})");
        auto *inner = t.add(
            outer,
            R"({"width":150,"height":100,"flexShrink":0,"overflow":"scroll","overflowX":"hidden","overscrollBehaviorY":"contain"})");
        auto *row = t.add(inner, R"({"height":300,"flexShrink":0})");
        t.add(outer, R"({"width":400,"height":400,"flexShrink":0})");
        t.settle();
        inner->layout.scrollY = maxScrollY(inner);

        const ScrollRoute route = routeScroll(row, 10.0f, 10.0f);

        CHECK(route.target == outer);
        CHECK(route.dx == 10.0f);
        CHECK(route.dy == 0.0f);
    }

    TEST_CASE("scroll route: a wheel contained on both axes is swallowed, without the sideways fallback") {
        LayoutTree t;
        auto *row = t.add(
            t.root,
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflow":"scroll","overflowY":"hidden"})");
        auto *inner = t.add(
            row,
            R"({"width":150,"height":100,"flexShrink":0,"display":"flex","flexDirection":"row","overflow":"scroll","overflowY":"hidden"})");
        auto *cell = t.add(inner, R"({"width":300,"height":50,"flexShrink":0})");
        t.add(row, R"({"width":150,"height":50,"flexShrink":0})");
        t.settle();
        inner->layout.scrollX = maxScrollX(inner);
        REQUIRE(maxScrollX(row) > 0.0f);

        CHECK(routeWheel(cell, 0.0f, 1.0f).target == row);

        t.props(inner, R"({"overscrollBehavior":"contain"})");
        t.settle();
        const ScrollRoute contained = routeWheel(cell, 0.0f, 1.0f);
        CHECK(contained.target == nullptr);
        CHECK(routeScroll(cell, 0.0f, 1.0f).target == nullptr);
    }

    TEST_CASE("scroll route: a horizontal wheel delta scrolls a sideways scroller right") {
        WheelFixture f;
        PrimitiveNode *row = f.row(f.tree.root, kRowOnlyX);
        f.tree.settle();

        CHECK(f.send(wheel(50.0f, 20.0f, 1.0f, 0.0f)));
        CHECK(scrollDestinationX(row) > 0.0f);
        CHECK(scrollDestinationY(row) == 0.0f);

        for (int i = 0; i < 30; ++i) f.tree.layout.tickScrollMomentum(1.0f / 60.0f);
        CHECK(row->layout.scrollX > 0.0f);
    }

    TEST_CASE("scroll route: Shift turns a vertical wheel sideways, down meaning right") {
        WheelFixture f;
        PrimitiveNode *s = f.tree.add(f.tree.root, kScroller);
        f.tree.add(s, R"({"width":450,"height":400,"flexShrink":0})");
        f.tree.settle();

        CHECK(f.send(wheel(50.0f, 50.0f, 0.0f, -1.0f, CREACT_KMOD_SHIFT)));
        CHECK(scrollDestinationX(s) > 0.0f);
        CHECK(scrollDestinationY(s) == 0.0f);

        CHECK(f.send(wheel(50.0f, 50.0f, 0.0f, -1.0f)));
        CHECK(scrollDestinationY(s) > 0.0f);
    }

    TEST_CASE("scroll route: a vertical wheel over a container that only scrolls sideways scrolls it sideways") {
        WheelFixture f;
        PrimitiveNode *row = f.row(f.tree.root, kRowOnlyX);
        f.tree.settle();

        CHECK(f.send(wheel(50.0f, 20.0f, 0.0f, -1.0f)));
        CHECK(scrollDestinationX(row) > 0.0f);

        stopScrollMotion(row);
        CHECK_FALSE(f.send(wheel(50.0f, 20.0f, 0.0f, 1.0f)));
        CHECK(scrollDestinationX(row) == 0.0f);
    }

    TEST_CASE("scroll route: a vertical wheel prefers any vertical scroller over turning sideways") {
        WheelFixture f;
        PrimitiveNode *page = f.tree.add(f.tree.root, R"({"width":300,"height":200,"overflow":"scroll"})");
        PrimitiveNode *row = f.row(page, kRowOnlyX);
        f.tree.add(page, R"({"height":400,"flexShrink":0})");
        f.tree.settle();

        CHECK(f.send(wheel(50.0f, 20.0f, 0.0f, -1.0f)));
        CHECK(scrollDestinationY(page) > 0.0f);
        CHECK(scrollDestinationX(row) == 0.0f);

        stopScrollMotion(page);
        page->layout.scrollY = maxScrollY(page);
        const ScrollRoute atPageEnd = routeWheel(row->children[0], 0.0f, 1.0f);
        CHECK(atPageEnd.target == row);
        CHECK(atPageEnd.dx == 1.0f);
        CHECK(atPageEnd.dy == 0.0f);
    }

    TEST_CASE("scroll route: a vertical scroller at its end inside a sideways one does not turn the wheel sideways") {
        WheelFixture f;
        PrimitiveNode *row = f.tree.add(f.tree.root, kRowOnlyX);
        PrimitiveNode *column = f.tree.add(row, R"({"width":150,"height":100,"flexShrink":0,"overflow":"scroll"})");
        f.tree.add(column, R"({"height":300,"flexShrink":0})");
        addChildren(f.tree, row, kColumn, 2);
        f.tree.settle();
        REQUIRE(maxScrollX(row) > 0.0f);

        CHECK(f.send(wheel(50.0f, 50.0f, 0.0f, -1.0f)));
        CHECK(scrollDestinationY(column) > 0.0f);

        stopScrollMotion(column);
        column->layout.scrollY = maxScrollY(column);
        CHECK_FALSE(f.send(wheel(50.0f, 50.0f, 0.0f, -1.0f)));
        CHECK(scrollDestinationX(row) == 0.0f);

        CHECK(f.send(wheel(50.0f, 50.0f, 1.0f, 0.0f)));
        CHECK(scrollDestinationX(row) > 0.0f);
    }

    TEST_CASE("scroll route: nested scrollers each take the axis they can move") {
        WheelFixture f;
        PrimitiveNode *outer = f.tree.add(
            f.tree.root, R"({"width":300,"height":200,"overflow":"scroll","overflowX":"hidden","overflowY":"auto"})");
        PrimitiveNode *inner = f.row(outer, kRowOnlyX);
        f.tree.add(outer, R"({"height":400,"flexShrink":0})");
        f.tree.settle();

        CHECK(nearestScrollableToward(inner, 10.0f, 0.0f) == inner);
        CHECK(nearestScrollableToward(inner, 0.0f, 10.0f) == outer);
        CHECK(nearestScrollableToward(inner, -10.0f, 0.0f) == nullptr);

        inner->layout.scrollX = maxScrollX(inner);
        CHECK(nearestScrollableToward(inner, 10.0f, 0.0f) == nullptr);
        CHECK(nearestScrollableToward(inner, -10.0f, 0.0f) == inner);

        const ScrollRoute diagonal = routeWheel(inner, -1.0f, 1.0f);
        CHECK(diagonal.target == inner);
        CHECK(diagonal.dx == -1.0f);
        CHECK(diagonal.dy == 0.0f);
    }
}
