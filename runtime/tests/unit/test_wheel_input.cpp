#include <doctest/doctest.h>

#include "input/router/scroll.h"

namespace creact::test {
    namespace {
        constexpr float kNotchPx = 100.0f;

        creact_scroll_event notch(float dx, float dy, bool precise = false) {
            creact_scroll_event ev{};
            ev.delta_x = dx;
            ev.delta_y = dy;
            ev.precise = precise ? 1 : 0;

            return ev;
        }

        PlatformConventions wheelSettings(float lines, float linePx, float chars) {
            PlatformConventions c;
            c.wheelLinesPerNotch = lines;
            c.wheelLinePx = linePx;
            c.wheelCharsPerNotch = chars;

            return c;
        }
    }

    TEST_CASE("wheel input: precise deltas are scaled to pixels and y is flipped") {
        const WheelInput in = wheelInputFor(notch(2.0f, 3.0f, true), 2.0f, 3.0f, nullptr);

        CHECK(in.x == doctest::Approx(4.0f));
        CHECK(in.y == doctest::Approx(-9.0f));
        CHECK(in.deltaMode == WheelDeltaMode::Pixel);
        CHECK(in.precise);
    }

    TEST_CASE("wheel input: one notch without conventions is 100px on either axis") {
        const WheelInput in = wheelInputFor(notch(1.0f, -1.0f), 2.0f, 2.0f, nullptr);

        CHECK(in.x == doctest::Approx(kNotchPx));
        CHECK(in.y == doctest::Approx(kNotchPx));
        CHECK(in.deltaMode == WheelDeltaMode::Pixel);
        CHECK_FALSE(in.precise);
    }

    TEST_CASE("wheel input: the platform's lines, line height and characters per notch scale the notch") {
        const PlatformConventions c = wheelSettings(5.0f, 20.0f, 2.0f);
        const WheelInput in = wheelInputFor(notch(1.0f, -1.0f), 1.0f, 1.0f, &c);

        CHECK(in.x == doctest::Approx(40.0f));
        CHECK(in.y == doctest::Approx(100.0f));
    }

    TEST_CASE("wheel input: a negative lines setting scrolls by pages and keeps the raw notches") {
        const PlatformConventions c = wheelSettings(-1.0f, 20.0f, 2.0f);
        const WheelInput in = wheelInputFor(notch(1.0f, -2.0f), 1.0f, 1.0f, &c);

        CHECK(in.x == doctest::Approx(1.0f));
        CHECK(in.y == doctest::Approx(2.0f));
        CHECK(in.deltaMode == WheelDeltaMode::Page);
    }

    TEST_CASE("wheel input: a missing line height or character count falls back to the defaults") {
        const PlatformConventions c = wheelSettings(6.0f, 0.0f, -1.0f);
        const WheelInput in = wheelInputFor(notch(1.0f, -1.0f), 1.0f, 1.0f, &c);

        CHECK(in.x == doctest::Approx(kNotchPx));
        CHECK(in.y == doctest::Approx(2.0f * kNotchPx));
    }
}
