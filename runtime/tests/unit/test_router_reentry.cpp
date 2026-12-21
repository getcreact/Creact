#include "event_builders.h"
#include "nested_boxes_fixture.h"
#include "router_harness.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("router reentry: a handler that destroys its own node mid-bubble never touches the freed node") {
        NestedBoxes s;
        s.h.driver.onEvent = [&s](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, s.inner->handle, "pointerDown")) s.h.tree.destroy(s.inner, *s.h.router);
        };

        s.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));
        s.h.tick();

        CHECK(s.h.saw(s.outer->handle, "pointerDown"));
        CHECK_FALSE(s.h.sawAnything(s.h.tree.poison.handle));
        CHECK(s.h.typesFor(s.inner->handle) == std::vector<std::string>{"pointerOver", "pointerEnter", "pointerDown"});
    }

    TEST_CASE("router reentry: a pointerMove handler that destroys the hovered node during a drag never walks the freed node") {
        NestedBoxes s;
        s.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 150.0f, 150.0f));
        s.h.tick();
        s.h.driver.onEvent = [&s](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, s.inner->handle, "pointerMove")) s.h.tree.destroy(s.inner, *s.h.router);
        };
        s.h.clear();

        s.h.send(pointerMove(10.0f, 10.0f));
        s.h.tick();

        CHECK(s.h.count(s.outer->handle, "pointerMove") == 1);
        CHECK_FALSE(s.h.sawAnything(s.h.tree.poison.handle));
    }

    TEST_CASE("router reentry: destroying the hovered node still lets its ancestors receive pointerLeave") {
        NestedBoxes s;
        s.h.send(pointerMove(10.0f, 10.0f));
        s.h.tick();
        REQUIRE(s.h.saw(s.outer->handle, "pointerEnter"));

        s.h.tree.destroy(s.inner, *s.h.router);
        s.h.tree.settle();
        s.h.clear();
        s.h.send(pointerMove(300.0f, 250.0f));
        s.h.tick();

        CHECK(s.h.saw(s.outer->handle, "pointerLeave"));
        CHECK_FALSE(s.h.sawAnything(s.h.tree.poison.handle));
    }

    TEST_CASE("router reentry: a pointerDown handler that moves focus keeps it") {
        RouterHarness h;
        PrimitiveNode *label = h.tree.add(h.tree.root, R"({"width":100,"height":30})");
        PrimitiveNode *field = h.tree.add(h.tree.root, R"({"width":100,"height":30})", PrimitiveType::TextInput);
        h.tree.settle();
        h.driver.onEvent = [&](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, label->handle, "pointerDown")) h.router->setFocus(field);
        };

        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));

        CHECK(h.saw(field->handle, "focus"));
        CHECK_FALSE(h.saw(field->handle, "blur"));
        CHECK_FALSE(h.saw(label->handle, "focus"));
    }

    TEST_CASE("router reentry: a node created at a just-freed address inside one dispatch still receives its events") {
        RouterHarness h;
        PrimitiveNode *button = h.tree.add(h.tree.root, R"({"width":100,"height":30})");
        PrimitiveNode *field = h.tree.add(h.tree.root, R"({"width":100,"height":30})", PrimitiveType::TextInput);
        h.tree.settle();
        h.driver.onEvent = [&](uint32_t handle, const std::string &json) {
            if (!isEventFor(handle, json, button->handle, "pointerDown")) return;

            h.router->onNodeDestroyed(field);
            h.router->onNodeCreated(field);
            h.router->setFocus(field);
        };

        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 10.0f, 10.0f));

        CHECK(h.saw(field->handle, "focus"));
    }

    TEST_CASE("router reentry: a blur handler that moves focus elsewhere wins over the focus change that caused it") {
        RouterHarness h;
        PrimitiveNode *first = h.tree.add(h.tree.root);
        PrimitiveNode *second = h.tree.add(h.tree.root);
        PrimitiveNode *third = h.tree.add(h.tree.root);
        h.tree.settle();
        h.router->setFocus(first);
        h.driver.onEvent = [&](uint32_t handle, const std::string &json) {
            if (isEventFor(handle, json, first->handle, "blur")) h.router->setFocus(third);
        };
        h.clear();

        h.router->setFocus(second);

        CHECK(h.count(third->handle, "focus") == 1);
        CHECK_FALSE(h.saw(second->handle, "focus"));
    }
}
