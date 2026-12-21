#include "keyframe_fixtures.h"
#include "motion_fixture.h"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("animation events: start, iteration and end in order with elapsed times") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        t.add(t.root, R"({"animation":"fade 100ms linear 3"})");
        t.tick(0.0);
        CHECK(t.events() == std::vector<std::string>{"animationstart:fade@0"});
        t.tick(150.0);
        CHECK(t.events() == std::vector<std::string>{"animationiteration:fade@100"});
        t.tick(250.0);
        CHECK(t.events() == std::vector<std::string>{"animationiteration:fade@200"});
        t.tick(400.0);
        CHECK(t.events() == std::vector<std::string>{"animationend:fade@300"});
        t.tick(500.0);
        CHECK(t.events().empty());
    }

    TEST_CASE("animation events: a frame that skips the whole animation fires start and end") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        t.add(t.root, R"({"animation":"fade 10ms linear 20ms"})");
        t.tick(5.0);
        CHECK(t.events().empty());
        t.tick(100.0);
        CHECK(t.events() == std::vector<std::string>{"animationstart:fade@0", "animationend:fade@10"});
    }

    TEST_CASE("animation events: negative delay reports where it started") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        t.add(t.root, R"({"animation":"fade 100ms linear -30ms"})");
        t.tick(0.0);
        CHECK(t.events() == std::vector<std::string>{"animationstart:fade@30"});
    }
}
