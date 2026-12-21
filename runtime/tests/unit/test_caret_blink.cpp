#include <doctest/doctest.h>

#include "render/caret/caret_blink.h"
#include "render/primitive_node.h"

#include <limits>

namespace creact::test {
    namespace {
        constexpr float kInfinity = std::numeric_limits<float>::infinity();

        PrimitiveNode focusedNode(const char *value, int caret) {
            PrimitiveNode n;
            n.type = PrimitiveType::TextInput;
            n.layout.w = 200;
            n.layout.h = 30;
            n.paint.textValue = value;
            n.editInput().caretPos = caret;
            n.editInput().focused = true;

            return n;
        }
    }

    TEST_CASE("caret blink: a focused input toggles every interval and owes a redraw at each toggle") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.track(&n);

        CHECK_FALSE(blink.update(1000.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1000.0) == doctest::Approx(0.529f));

        CHECK_FALSE(blink.update(1500.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1500.0) == doctest::Approx(0.029f));

        CHECK(blink.update(1529.0));
        CHECK_FALSE(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1529.0) == doctest::Approx(0.53f));

        CHECK(blink.update(2059.0));
        CHECK(n.editInput().caretVisible);
    }

    TEST_CASE("caret blink: typing, moving the caret or refocusing restarts the visible phase") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.track(&n);
        blink.update(0.0);

        REQUIRE(blink.update(600.0));
        REQUIRE_FALSE(n.editInput().caretVisible);
        n.paint.textValue = "abc";
        n.editInput().caretPos = 3;
        CHECK(blink.update(700.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(700.0) == doctest::Approx(0.529f));

        REQUIRE(blink.update(1300.0));
        n.editInput().caretPos = 1;
        CHECK(blink.update(1310.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1310.0) == doctest::Approx(0.529f));

        n.editInput().focused = false;
        CHECK_FALSE(blink.update(1400.0));
        CHECK(blink.secondsUntilNextToggle(1400.0) == kInfinity);
        n.editInput().focused = true;
        blink.update(5000.0);
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(5000.0) == doctest::Approx(0.529f));
    }

    TEST_CASE("caret blink: no focused, visible input means no deadline") {
        PrimitiveNode idle = focusedNode("", 0);
        idle.editInput().focused = false;
        PrimitiveNode collapsed = focusedNode("", 0);
        collapsed.layout.w = 0;
        CaretBlink blink;
        CHECK(blink.secondsUntilNextToggle(0.0) == kInfinity);

        blink.track(&idle);
        blink.track(&collapsed);
        CHECK_FALSE(blink.update(0.0));
        CHECK(blink.secondsUntilNextToggle(0.0) == kInfinity);
        CHECK_FALSE(blink.update(10000.0));
        CHECK(blink.secondsUntilNextToggle(10000.0) == kInfinity);
    }

    TEST_CASE("caret blink: an interval of 0 keeps the caret solid and never schedules a frame") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.setIntervalMs(0);
        blink.track(&n);

        CHECK_FALSE(blink.update(0.0));
        CHECK_FALSE(blink.update(10000.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(10000.0) == kInfinity);
    }

    TEST_CASE("caret blink: after the timeout the caret stays solid until the next edit restarts the blinking") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.setTimeoutMs(2000);
        blink.track(&n);
        blink.update(0.0);

        CHECK(blink.update(1900.0));
        CHECK_FALSE(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1900.0) == doctest::Approx(0.099f));

        CHECK(blink.update(2000.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(2000.0) == kInfinity);
        CHECK_FALSE(blink.update(10000.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(10000.0) == kInfinity);

        n.editInput().caretPos = 1;
        blink.update(10000.0);
        CHECK(blink.secondsUntilNextToggle(10000.0) == doctest::Approx(0.529f));
        CHECK(blink.update(10600.0));
        CHECK_FALSE(n.editInput().caretVisible);
    }

    TEST_CASE("caret blink: a caret already visible when the timeout falls owes no further frame") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.setTimeoutMs(1200);
        blink.track(&n);
        blink.update(0.0);

        CHECK_FALSE(blink.update(1100.0));
        REQUIRE(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(1100.0) == kInfinity);
        CHECK_FALSE(blink.update(1600.0));
        CHECK(n.editInput().caretVisible);
    }

    TEST_CASE("caret blink: only text inputs are tracked, and forget drops them") {
        PrimitiveNode input = focusedNode("", 0);
        PrimitiveNode box;
        CaretBlink blink;
        blink.track(&input);
        blink.track(&input);
        blink.track(&box);
        CHECK(blink.trackedCount() == 1);

        blink.forget(&input);
        CHECK(blink.trackedCount() == 0);
    }

    TEST_CASE("caret blink: focus moving to another input resets the first and starts a fresh phase on the second") {
        PrimitiveNode first = focusedNode("ab", 2);
        PrimitiveNode second = focusedNode("cd", 2);
        second.editInput().focused = false;
        CaretBlink blink;
        blink.track(&first);
        blink.track(&second);
        blink.update(0.0);
        REQUIRE(blink.update(600.0));
        REQUIRE_FALSE(first.editInput().caretVisible);

        first.editInput().focused = false;
        second.editInput().focused = true;
        blink.update(700.0);
        CHECK(first.editInput().caretVisible);
        CHECK(second.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(700.0) == doctest::Approx(0.529f));
        CHECK(blink.update(1229.0));
        CHECK_FALSE(second.editInput().caretVisible);
    }

    TEST_CASE("caret blink: a negative interval keeps the caret solid like 0") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.setIntervalMs(-5);
        blink.track(&n);

        CHECK_FALSE(blink.update(0.0));
        CHECK_FALSE(blink.update(10000.0));
        CHECK(n.editInput().caretVisible);
        CHECK(blink.secondsUntilNextToggle(10000.0) == kInfinity);
    }

    TEST_CASE("caret blink: a clock that goes back shows the caret instead of a negative phase") {
        PrimitiveNode n = focusedNode("ab", 2);
        CaretBlink blink;
        blink.track(&n);
        blink.update(1000.0);
        REQUIRE(blink.update(1600.0));
        REQUIRE_FALSE(n.editInput().caretVisible);

        CHECK(blink.update(400.0));
        CHECK(n.editInput().caretVisible);
    }
}
