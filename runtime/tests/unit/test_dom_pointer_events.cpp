#include "dom_events_fixture.h"
#include "string_search.h"

#include <algorithm>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("dom pointer events: a press is dispatched once, to the hit node, with its path and a local box per path node") {
        Page p;
        p.h.clear();
        p.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        const std::string json = p.h.lastJson(p.inner->handle, "pointerDown");

        CHECK(contains(json, pathOf({p.inner, p.outer, p.h.tree.root})));
        CHECK(contains(json, "\"local\":[10.00,10.00,50.00,50.00,10.00,10.00,200.00,100.00,"));
        CHECK(contains(json, "\"button\":0"));
        CHECK(contains(json, "\"buttons\":1"));
        CHECK(contains(json, "\"detail\":1"));
        CHECK(contains(json, "\"pointerType\":\"mouse\""));
        CHECK(contains(json, "\"pressure\":0.500"));
    }

    TEST_CASE("dom pointer events: pointerMove bubbles, and the pressed node hears it without repeating shared ancestors") {
        Page p;
        p.h.send(pointerMove(10.0f, 10.0f));
        p.h.tick();
        p.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        p.h.clear();

        p.h.send(pointerMove(150.0f, 50.0f));
        p.h.tick();

        CHECK(p.h.count(p.outer->handle, "pointerMove") == 1);
        CHECK(p.h.count(p.h.tree.root->handle, "pointerMove") == 1);
        CHECK(p.h.count(p.inner->handle, "pointerMove") == 1);
        CHECK(contains(p.h.lastJson(p.inner->handle, "pointerMove"), "\"buttons\":1"));
    }

    TEST_CASE("dom pointer events: pointerOut and pointerOver mark the leaf change, with relatedTarget") {
        Page p;
        p.h.send(pointerMove(10.0f, 10.0f));
        p.h.tick();
        p.h.clear();
        p.h.send(pointerMove(150.0f, 50.0f));
        p.h.tick();

        const std::string out = p.h.lastJson(p.inner->handle, "pointerOut");
        CHECK(contains(out, "\"relatedTarget\":" + std::to_string(p.outer->handle)));
        CHECK(contains(out, pathOf({p.inner, p.outer, p.h.tree.root})));
        const std::string over = p.h.lastJson(p.outer->handle, "pointerOver");
        CHECK(contains(over, "\"relatedTarget\":" + std::to_string(p.inner->handle)));
        const std::vector<std::string> innerTypes = p.h.typesFor(p.inner->handle);
        REQUIRE(innerTypes.size() >= 2);
        CHECK(innerTypes[0] == "pointerOut");
        CHECK(innerTypes[1] == "pointerLeave");
    }

    TEST_CASE("dom pointer events: a second click within the double-click time counts up and sends doubleClick") {
        Page p;
        click(p.h, 10.0f, 10.0f, CREACT_POINTER_BUTTON_PRIMARY, 1000000000ull);
        CHECK(contains(p.h.lastJson(p.inner->handle, "click"), "\"detail\":1"));
        CHECK_FALSE(p.h.saw(p.inner->handle, "doubleClick"));

        click(p.h, 11.0f, 11.0f, CREACT_POINTER_BUTTON_PRIMARY, 1200000000ull);
        CHECK(contains(p.h.lastJson(p.inner->handle, "click"), "\"detail\":2"));
        CHECK(p.h.count(p.inner->handle, "doubleClick") == 1);

        click(p.h, 11.0f, 11.0f, CREACT_POINTER_BUTTON_PRIMARY, 1400000000ull);
        CHECK(contains(p.h.lastJson(p.inner->handle, "click"), "\"detail\":3"));
        CHECK(p.h.count(p.inner->handle, "doubleClick") == 1);
    }

    TEST_CASE("dom pointer events: clicks too slow or too far apart start a new series") {
        Page p;
        click(p.h, 10.0f, 10.0f, CREACT_POINTER_BUTTON_PRIMARY, 1000000000ull);
        click(p.h, 10.0f, 10.0f, CREACT_POINTER_BUTTON_PRIMARY, 1700000000ull);
        CHECK(contains(p.h.lastJson(p.inner->handle, "click"), "\"detail\":1"));

        click(p.h, 30.0f, 30.0f, CREACT_POINTER_BUTTON_PRIMARY, 1800000000ull);
        CHECK(contains(p.h.lastJson(p.inner->handle, "click"), "\"detail\":1"));
        CHECK_FALSE(p.h.saw(p.inner->handle, "doubleClick"));
    }

    TEST_CASE("dom pointer events: the double-click time and distance come from the platform conventions") {
        Page p;
        PlatformConventions conventions;
        conventions.doubleClickMs = 900;
        conventions.doubleClickDistancePx = 30.0f;
        p.h.router->setConventions(&conventions);

        click(p.h, 10.0f, 10.0f, CREACT_POINTER_BUTTON_PRIMARY, 1000000000ull);
        click(p.h, 30.0f, 30.0f, CREACT_POINTER_BUTTON_PRIMARY, 1800000000ull);

        CHECK(p.h.count(p.inner->handle, "doubleClick") == 1);
    }

    TEST_CASE("dom pointer events: a secondary click sends contextMenu, then auxClick, and no click") {
        Page p;
        click(p.h, 10.0f, 10.0f, CREACT_POINTER_BUTTON_SECONDARY);
        const std::vector<std::string> types = p.h.typesFor(p.inner->handle);
        const auto at = [&](const char *t) { return std::find(types.begin(), types.end(), t) - types.begin(); };

        CHECK(p.h.saw(p.inner->handle, "contextMenu"));
        CHECK(at("contextMenu") < at("auxClick"));
        CHECK_FALSE(p.h.saw(p.inner->handle, "click"));
        CHECK(contains(p.h.lastJson(p.inner->handle, "contextMenu"), "\"button\":2"));
    }

    TEST_CASE("dom pointer events: a disabled node and everything inside it gets no click") {
        Page p;
        p.h.tree.props(p.outer, R"({"disabled":true})");
        click(p.h, 10.0f, 10.0f);

        CHECK(p.h.saw(p.inner->handle, "pointerUp"));
        CHECK_FALSE(p.h.saw(p.inner->handle, "click"));
        CHECK_FALSE(p.h.saw(p.outer->handle, "click"));
    }
}
