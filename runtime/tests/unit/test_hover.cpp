#include "event_builders.h"
#include "router_harness.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        creact_event wheelDownAt(float x, float y) {
            creact_event wheel = bareEvent(CREACT_EVENT_SCROLL);
            wheel.data.scroll.x = x;
            wheel.data.scroll.y = y;
            wheel.data.scroll.delta_y = -100.0f;
            wheel.data.scroll.precise = 1;

            return wheel;
        }
    }

    TEST_CASE("hover: plain motion enters and leaves every node up the ancestor chain") {
        RouterHarness h;
        PrimitiveNode *outer = h.tree.add(h.tree.root, R"({"width":200,"height":200})");
        PrimitiveNode *inner = h.tree.add(outer, R"({"width":50,"height":50})");
        h.tree.settle();

        h.send(pointerMove(10.0f, 10.0f));
        h.tick();

        CHECK(h.saw(inner->handle, "pointerEnter"));
        CHECK(h.saw(outer->handle, "pointerEnter"));
        CHECK(h.saw(h.tree.root->handle, "pointerEnter"));

        h.clear();
        h.send(pointerMove(300.0f, 250.0f));
        h.tick();

        CHECK(h.saw(inner->handle, "pointerLeave"));
        CHECK(h.saw(outer->handle, "pointerLeave"));
        CHECK_FALSE(h.saw(h.tree.root->handle, "pointerLeave"));
    }

    TEST_CASE("hover: a pointer entering the surface leaves the hover state to the first move") {
        RouterHarness h;
        h.tree.add(h.tree.root, R"({"width":200,"height":200})");
        h.tree.settle();

        CHECK_FALSE(h.send(bareEvent(CREACT_EVENT_POINTER_ENTER)));
        h.tick();
        CHECK(h.driver.setPropsCalls.empty());

        h.send(pointerMove(10.0f, 10.0f));
        h.tick();
        CHECK(h.saw(h.tree.root->handle, "pointerEnter"));
    }

    TEST_CASE("hover: a wheel scroll under a still pointer moves hover to the row now under it") {
        RouterHarness h;
        PrimitiveNode *scroller = h.tree.add(h.tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        PrimitiveNode *first = h.tree.add(scroller, R"({"width":200,"height":100,"flexShrink":0})");
        PrimitiveNode *second = h.tree.add(scroller, R"({"width":200,"height":100,"flexShrink":0})");
        h.tree.settle();

        h.send(pointerMove(50.0f, 50.0f));
        h.tick();
        REQUIRE(h.saw(first->handle, "pointerEnter"));

        h.clear();
        REQUIRE(h.send(wheelDownAt(50.0f, 50.0f)));
        h.tick();

        CHECK(h.saw(first->handle, "pointerLeave"));
        CHECK(h.saw(second->handle, "pointerEnter"));
    }

    TEST_CASE("hover: a hovered node detached from the tree gets its leave at the pointer position") {
        RouterHarness h;
        PrimitiveNode *outer = h.tree.add(h.tree.root, R"({"width":200,"height":200})");
        PrimitiveNode *inner = h.tree.add(outer, R"({"width":100,"height":100})");
        h.tree.settle();

        h.send(pointerMove(30.0f, 40.0f));
        h.tick();
        REQUIRE(h.saw(inner->handle, "pointerEnter"));

        h.clear();
        h.tree.layout.removeChild(outer, inner);
        h.tick();

        const std::string leave = h.lastJson(inner->handle, "pointerLeave");
        CHECK(leave.find("\"x\":30.00") != std::string::npos);
        CHECK(leave.find("\"y\":40.00") != std::string::npos);
    }
}
