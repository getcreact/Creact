#include "event_builders.h"
#include "router_harness.h"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    TEST_CASE("quiet events: a quiet wheel event still scrolls but is not sent to script") {
        RouterHarness h;
        std::string err;
        REQUIRE(h.js->evalBundle("__cr_input.setQuietEvents('wheel');", "<quiet>", &err));
        PrimitiveNode *scroller = h.tree.add(h.tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        h.tree.add(scroller, R"({"width":200,"height":100,"flexShrink":0})");
        h.tree.add(scroller, R"({"width":200,"height":100,"flexShrink":0})");
        h.tree.settle();
        creact_event wheel = bareEvent(CREACT_EVENT_SCROLL);
        wheel.data.scroll.x = 50.0f;
        wheel.data.scroll.y = 50.0f;
        wheel.data.scroll.delta_y = -100.0f;
        wheel.data.scroll.precise = 1;

        CHECK(h.send(wheel));

        CHECK(scroller->layout.scrollY > 0.0f);
        CHECK(h.countAll("wheel") == 0);
    }
}
