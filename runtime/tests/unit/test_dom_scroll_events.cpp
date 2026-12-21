#include "dom_events_fixture.h"
#include "string_search.h"

#include "layout/scroll_physics.h"

#include <string>

namespace creact::test {
    TEST_CASE("dom scroll events: arrow, page, Space, Home and End keys scroll the nearest scroll container") {
        ScrollPage s;
        const float max = s.scroller->layout.contentH - s.scroller->layout.h;
        REQUIRE(max > 100.0f);

        press(s.h, "Down");
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(40.0f));
        press(s.h, "Up");
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(0.0f));
        press(s.h, "PageDown");
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(87.5f));
        press(s.h, "Space", CREACT_KMOD_SHIFT);
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(0.0f));
        press(s.h, "End");
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(max));
        press(s.h, "Home");
        CHECK(scrollDestinationY(s.scroller) == doctest::Approx(0.0f));
    }

    TEST_CASE("dom scroll events: keys do not scroll from inside a text field, nor when the keyDown was prevented") {
        ScrollPage s;
        PrimitiveNode *field = s.h.tree.add(s.scroller,
                                            R"({"position":"absolute","left":0,"top":0,"width":100,"height":30})",
                                            PrimitiveType::TextInput);
        s.h.tree.settle();
        s.h.router->setFocus(field);
        s.scroller->layout.scrollY = 0.0f;
        press(s.h, "PageDown");
        CHECK(s.scroller->layout.scrollY == doctest::Approx(0.0f));

        ScrollPage t;
        preventWhere(t.h, "keyDown", "ArrowDown");
        press(t.h, "Down");
        CHECK(t.scroller->layout.scrollY == doctest::Approx(0.0f));
    }

    TEST_CASE("dom scroll events: Tab scrolls the newly focused node into view by the least amount") {
        ScrollPage s;
        press(s.h, "Tab");
        REQUIRE(s.h.saw(s.below->handle, "focus"));

        CHECK(s.scroller->layout.scrollY == doctest::Approx(230.0f));
    }

    TEST_CASE("dom scroll events: a pointer focus does not scroll") {
        ScrollPage s;
        s.scroller->layout.scrollY = 250.0f;
        click(s.h, 10.0f, s.below->layout.y - 250.0f + 25.0f);
        REQUIRE(s.h.saw(s.below->handle, "focus"));

        CHECK(s.scroller->layout.scrollY == doctest::Approx(250.0f));
    }

    TEST_CASE("dom scroll events: a scroll offset change sends scroll on the next tick, once") {
        ScrollPage s;
        s.h.tick();
        s.h.clear();
        press(s.h, "Down");
        s.h.tree.layout.tickScrollMomentum(1.0f);
        s.h.tick();
        s.h.tick();

        CHECK(s.h.count(s.scroller->handle, "scroll") == 1);
        CHECK(contains(s.h.lastJson(s.scroller->handle, "scroll"), "\"scrollTop\":40.00"));
        CHECK(contains(s.h.lastJson(s.scroller->handle, "scroll"), pathOf({s.scroller, s.h.tree.root})));
    }

    TEST_CASE("dom scroll events: the wheel sends a cancelable wheel event before it scrolls") {
        ScrollPage s;
        creact_event wheel = bareEvent(CREACT_EVENT_SCROLL);
        wheel.data.scroll.x = 10.0f;
        wheel.data.scroll.y = 10.0f;
        wheel.data.scroll.delta_y = -1.0f;
        s.h.send(wheel);
        const std::string json = s.h.lastJson(s.spacer->handle, "wheel");
        CHECK(contains(json, "\"deltaY\":100.00"));
        CHECK(contains(json, "\"deltaMode\":0"));
        CHECK(scrollDestinationY(s.scroller) > 0.0f);

        ScrollPage t;
        preventWhere(t.h, "wheel");
        t.h.send(wheel);
        CHECK(scrollDestinationY(t.scroller) == 0.0f);
    }
}
