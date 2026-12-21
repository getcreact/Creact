#include <doctest/doctest.h>

#include "motion_fixture.h"

namespace creact::test {
    TEST_CASE("starting-style: a mounted element transitions in from its starting style") {
        MotionTree t;
        auto *box = t.add(
            t.root,
            R"J({"opacity":1,"starting:opacity":0,"transform":"none",)J"
            R"J("starting:transform":"translateX(-20px)","transition":"opacity 100ms linear, transform 100ms linear"})J");
        t.tick(0.0);
        CHECK(box->paint.opacity == doctest::Approx(0.0f));
        t.tick(50.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(box->paint.transform.tx == doctest::Approx(-10.0f));
        t.tick(100.0);
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(box->paint.transform.isIdentity());
    }

    TEST_CASE("starting-style: it only applies to the first style") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":1,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"starting:opacity":0,"width":5})");
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
    }

    TEST_CASE("starting-style: it does not apply to an element first styled empty") {
        MotionTree t;
        auto *box = t.add(t.root, R"({})");
        t.props(box, R"({"opacity":1,"starting:opacity":0,"transition":"opacity 100ms linear"})");
        t.tick(50.0);

        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
    }

    TEST_CASE("starting-style: without a matching transition the starting style has no effect") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":1,"starting:opacity":0,"transition":"transform 100ms"})");
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
    }

    TEST_CASE("starting-style: class rules carry it too") {
        MotionTree t;
        REQUIRE(t.loadStyles(R"({"fade-in":{"opacity":1,"starting:opacity":0,"transition":"opacity 100ms linear"}})"));
        auto *box = t.add(t.root, R"({"className":["fade-in"]})");
        t.tick(50.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }
}
