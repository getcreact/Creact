#include <doctest/doctest.h>

#include "motion_fixture.h"

namespace creact::test {
    TEST_CASE("transition: the first style of an element never transitions") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0.3,"transition":"opacity 100ms"})");
        CHECK(box->paint.opacity == doctest::Approx(0.3f));
        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
    }

    TEST_CASE("transition: adding the transition and changing the value in one update animates") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0})");
        t.props(box, R"({"opacity":1,"transition":"opacity 100ms linear"})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: an element first styled empty animates its first real style change") {
        MotionTree t;
        auto *box = t.add(t.root, R"({})");
        t.props(box, R"({"opacity":0.2,"transition":"opacity 100ms linear"})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.6f));
    }

    TEST_CASE("transition: classes added after an empty first style animate too") {
        MotionTree t;
        REQUIRE(t.loadStyles(R"({"faded":{"opacity":0.2,"transition":"opacity 100ms linear"}})"));
        auto *box = t.add(t.root, R"({})");
        t.props(box, R"({"className":["faded"]})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(0.6f));
    }

    TEST_CASE("transition: a class without timing keys creates no animator") {
        MotionTree t;
        REQUIRE(t.loadStyles(R"({"plain":{"opacity":0.5}})"));
        auto *box = t.add(t.root, R"({"className":["plain"]})");
        t.props(box, R"({"opacity":0.2})");

        CHECK(box->animator == nullptr);
        CHECK(box->paint.opacity == doctest::Approx(0.2f));
    }
}
