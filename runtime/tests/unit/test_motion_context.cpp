#include "layout/animation/motion_context.h"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("motion context: a positive delay starts at zero elapsed time") {
        CHECK(elapsedAtStartMs(200.0, 1000.0) == 0.0);
    }

    TEST_CASE("motion context: a negative delay skips ahead, capped at the active duration") {
        CHECK(elapsedAtStartMs(-300.0, 1000.0) == 300.0);
        CHECK(elapsedAtStartMs(-1500.0, 1000.0) == 1000.0);
        CHECK(elapsedAtStartMs(-300.0, 0.0) == 0.0);
        CHECK(elapsedAtStartMs(0.0, 0.0) == 0.0);
    }

    TEST_CASE("motion context: merging tick results ORs each flag on its own") {
        MotionTickResult r;
        r.merge({.paint = true});
        CHECK_FALSE(r.active);
        CHECK(r.paint);
        CHECK_FALSE(r.inheritance);
        CHECK_FALSE(r.layout);

        r.merge({.active = true, .layout = true});
        CHECK(r.active);
        CHECK(r.paint);
        CHECK_FALSE(r.inheritance);
        CHECK(r.layout);

        r.merge({});
        CHECK(r.active);
        CHECK(r.paint);
        CHECK_FALSE(r.inheritance);
        CHECK(r.layout);
    }

    TEST_CASE("motion context: milliseconds convert to seconds and never yield negative zero") {
        CHECK(secondsWithoutNegativeZero(1500.0) == 1.5);
        CHECK_FALSE(std::signbit(secondsWithoutNegativeZero(-0.0)));
        CHECK(secondsWithoutNegativeZero(-250.0) == -0.25);
    }

    TEST_CASE("motion context: emit queues the event with its elapsed time in seconds") {
        MotionEventQueue queue;
        const MotionContext ctx{.events = &queue};
        CHECK(queue.empty());

        ctx.emit(MotionEventType::TransitionStart, nullptr, std::string("opacity"), 250.0);
        const std::vector<MotionDispatch> sent = queue.drain();
        REQUIRE(sent.size() == 1);
        CHECK(sent[0].json.find(R"("elapsedTime":0.25)") != std::string::npos);
    }
}
