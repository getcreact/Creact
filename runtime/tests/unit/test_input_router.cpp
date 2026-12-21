#include "event_builders.h"
#include "nested_boxes_fixture.h"
#include "router_harness.h"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("input router: a move queued before pointerUp is delivered before it") {
        NestedBoxes s;
        s.h.send(pointerMove(10.0f, 10.0f));
        s.h.tick();
        s.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        s.h.clear();

        s.h.send(pointerMove(20.0f, 20.0f));
        s.h.send(pointerAt(CREACT_EVENT_POINTER_UP, 20.0f, 20.0f));
        s.h.tick();

        CHECK(s.h.typesFor(s.inner->handle) == std::vector<std::string>{"pointerMove", "pointerUp", "click"});
    }

    TEST_CASE("input router: only the primary button clicks, other buttons auxClick") {
        NestedBoxes s;
        s.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f, CREACT_POINTER_BUTTON_SECONDARY));
        s.h.send(pointerAt(CREACT_EVENT_POINTER_UP, 10.0f, 10.0f, CREACT_POINTER_BUTTON_SECONDARY));

        CHECK_FALSE(s.h.saw(s.inner->handle, "click"));
        CHECK(s.h.saw(s.inner->handle, "auxClick"));

        s.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        s.h.send(pointerAt(CREACT_EVENT_POINTER_UP, 10.0f, 10.0f));

        CHECK(s.h.saw(s.inner->handle, "click"));
    }

    TEST_CASE("input router: pressing one child and releasing on its sibling clicks their shared parent") {
        RouterHarness h;
        PrimitiveNode *button = h.tree.add(h.tree.root, R"({"width":200,"height":40,"flexDirection":"row"})");
        PrimitiveNode *icon = h.tree.add(button, R"({"width":40,"height":40})");
        PrimitiveNode *label = h.tree.add(button, R"({"width":120,"height":40})");
        h.tree.settle();

        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        h.send(pointerAt(CREACT_EVENT_POINTER_UP, 100.0f, 10.0f));

        CHECK(h.count(button->handle, "click") == 1);
        CHECK_FALSE(h.saw(icon->handle, "click"));
        CHECK_FALSE(h.saw(label->handle, "click"));
    }

    TEST_CASE("input router: lifting a finger ends the hover it started") {
        NestedBoxes s;
        s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 10.0f, 10.0f));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 10.0f, 10.0f));
        s.h.tick();

        CHECK(s.h.saw(s.inner->handle, "click"));
        CHECK(s.h.saw(s.inner->handle, "pointerLeave"));
        CHECK(s.h.saw(s.outer->handle, "pointerLeave"));
        CHECK_FALSE(s.h.router->cursorHovered());
    }

    TEST_CASE("input router: a cancelled touch releases the pointer capture it took") {
        NestedBoxes s;
        REQUIRE(s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 10.0f, 10.0f)));
        REQUIRE(s.h.saw(s.inner->handle, "pointerDown"));

        s.h.clear();
        CHECK(s.h.send(touchAt(CREACT_EVENT_TOUCH_CANCEL, 10.0f, 10.0f)));
        s.h.tick();
        CHECK(s.h.saw(s.inner->handle, "pointerLeave"));

        s.h.clear();
        s.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 150.0f, 150.0f));
        s.h.tick();

        CHECK(s.h.saw(s.outer->handle, "pointerUp"));
        CHECK_FALSE(s.h.saw(s.inner->handle, "pointerUp"));
    }

    TEST_CASE("input router: a second finger does not steal or release the first finger's capture") {
        NestedBoxes s;
        s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 10.0f, 10.0f, 1));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 150.0f, 150.0f, 2));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 150.0f, 150.0f, 2));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 10.0f, 10.0f, 1));

        CHECK(s.h.saw(s.inner->handle, "click"));
        CHECK(s.h.count(s.outer->handle, "click") == 1);
    }

    TEST_CASE("input router: a second finger lifting keeps the first finger's buttons on its moves") {
        NestedBoxes s;
        s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 10.0f, 10.0f, 1));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_DOWN, 150.0f, 150.0f, 2));
        s.h.send(touchAt(CREACT_EVENT_TOUCH_UP, 150.0f, 150.0f, 2));
        s.h.clear();

        s.h.send(touchAt(CREACT_EVENT_TOUCH_MOVE, 12.0f, 12.0f, 1));
        s.h.tick();

        CHECK(s.h.lastJson(s.inner->handle, "pointerMove").find("\"buttons\":1") != std::string::npos);
    }
}
