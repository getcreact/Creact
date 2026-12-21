#include <doctest/doctest.h>

#include "input/router/context.h"
#include "input/router/pointer_state.h"

#include "creact/creact_event.h"

#include <cstdint>

namespace creact::test {
    namespace {
        PointerSample sampleAt(int button, float x, float y, double timeMs, uint32_t pointerId = 0) {
            PointerSample p;
            p.button = button;
            p.x = x;
            p.y = y;
            p.timeMs = timeMs;
            p.id = pointerId;

            return p;
        }

        struct Pointer {
            RouterContext ctx{nullptr};
            PointerState state{ctx};

            PointerSample down(int button, float x = 10.0f, float y = 10.0f, double timeMs = 1000.0,
                               uint32_t pointerId = 0) {
                PointerSample p = sampleAt(button, x, y, timeMs, pointerId);
                state.stampDown(p);

                return p;
            }

            PointerSample up(int button, double timeMs = 1000.0, uint32_t pointerId = 0) {
                PointerSample p = sampleAt(button, 10.0f, 10.0f, timeMs, pointerId);
                state.stampUp(p);

                return p;
            }
        };
    }

    TEST_CASE("pointer state: button bits follow the W3C buttons mask and are 0 for unknown buttons") {
        CHECK(buttonBit(CREACT_POINTER_BUTTON_PRIMARY) == 1u);
        CHECK(buttonBit(CREACT_POINTER_BUTTON_SECONDARY) == 2u);
        CHECK(buttonBit(CREACT_POINTER_BUTTON_MIDDLE) == 4u);
        CHECK(buttonBit(CREACT_POINTER_BUTTON_X1) == 8u);
        CHECK(buttonBit(CREACT_POINTER_BUTTON_X2) == 16u);
        CHECK(buttonBit(-1) == 0u);
        CHECK(buttonBit(99) == 0u);
    }

    TEST_CASE("pointer state: the buttons mask tracks two held buttons released in the other order") {
        Pointer s;

        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY).buttons == 1u);
        CHECK(s.down(CREACT_POINTER_BUTTON_SECONDARY).buttons == 3u);
        CHECK(s.up(CREACT_POINTER_BUTTON_PRIMARY).buttons == 2u);
        CHECK(s.up(CREACT_POINTER_BUTTON_SECONDARY).buttons == 0u);
        CHECK(s.state.buttons() == 0u);
    }

    TEST_CASE("pointer state: each pointer keeps its own held buttons") {
        Pointer s;
        s.down(CREACT_POINTER_BUTTON_PRIMARY, 10.0f, 10.0f, 1000.0, 1);
        s.down(CREACT_POINTER_BUTTON_SECONDARY, 10.0f, 10.0f, 1000.0, 2);

        CHECK(s.state.buttons(1) == 1u);
        CHECK(s.state.buttons(2) == 2u);
        CHECK(s.state.buttons() == 3u);

        CHECK(s.up(CREACT_POINTER_BUTTON_PRIMARY, 1100.0, 1).buttons == 0u);
        CHECK(s.state.buttons(1) == 0u);
        CHECK(s.state.buttons(2) == 2u);
    }

    TEST_CASE("pointer state: presses close in time and space count up a click series") {
        Pointer s;

        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY, 10.0f, 10.0f, 1000.0).clicks == 1);
        CHECK(s.up(CREACT_POINTER_BUTTON_PRIMARY).clicks == 1);
        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY, 12.0f, 9.0f, 1200.0).clicks == 2);
        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY, 13.0f, 13.0f, 1400.0).clicks == 3);
    }

    TEST_CASE("pointer state: a click series restarts on another button, a late press or a far press") {
        Pointer s;
        s.down(CREACT_POINTER_BUTTON_PRIMARY, 10.0f, 10.0f, 1000.0);

        CHECK(s.down(CREACT_POINTER_BUTTON_SECONDARY, 10.0f, 10.0f, 1100.0).clicks == 1);
        CHECK(s.down(CREACT_POINTER_BUTTON_SECONDARY, 10.0f, 10.0f, 1700.0).clicks == 1);
        CHECK(s.down(CREACT_POINTER_BUTTON_SECONDARY, 20.0f, 10.0f, 1800.0).clicks == 1);
        CHECK(s.down(CREACT_POINTER_BUTTON_SECONDARY, 20.0f, 10.0f, 1900.0).clicks == 2);
    }

    TEST_CASE("pointer state: the click series honours the platform double click time and distance") {
        Pointer s;
        PlatformConventions conventions;
        conventions.doubleClickMs = 100;
        conventions.doubleClickDistancePx = 20.0f;
        s.ctx.conventions = &conventions;
        s.down(CREACT_POINTER_BUTTON_PRIMARY, 10.0f, 10.0f, 1000.0);

        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY, 25.0f, 25.0f, 1090.0).clicks == 2);
        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY, 10.0f, 10.0f, 1200.0).clicks == 1);
    }

    TEST_CASE("pointer state: cancel clears the held buttons and the click series") {
        Pointer s;
        s.down(CREACT_POINTER_BUTTON_PRIMARY);
        s.state.cancel();

        CHECK(s.state.buttons() == 0u);
        CHECK(s.down(CREACT_POINTER_BUTTON_PRIMARY).clicks == 1);
    }
}
