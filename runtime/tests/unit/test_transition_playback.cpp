#include <doctest/doctest.h>

#include "motion_fixture.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        size_t transitionsFor(PrimitiveNode *n, AnimatableProp prop) {
            size_t count = 0;
            for (const auto &tr: n->animator->transitions) {
                if (tr.prop == prop) ++count;
            }

            return count;
        }
    }

    TEST_CASE("transition: an unrelated update mid-width-transition keeps heading to the target") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":0,"height":10,"transition":"width 100ms linear"})");
        t.settle();
        t.props(box, R"({"width":100})");
        t.tick(50.0);
        t.settle();
        REQUIRE(box->layout.w == doctest::Approx(50.0f));

        t.props(box, R"({"height":20})");

        CHECK(transitionsFor(box, AnimatableProp::Width) == 1);
        t.tick(100.0);
        t.settle();
        CHECK(box->layout.w == doctest::Approx(100.0f));
    }

    TEST_CASE("transition: an unrelated update mid-opacity-transition keeps the animated value") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);
        REQUIRE(box->paint.opacity == doctest::Approx(0.5f));

        t.props(box, R"({"width":30})");

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(transitionsFor(box, AnimatableProp::Opacity) == 1);
        t.tick(100.0);
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
    }

    TEST_CASE("transition: retargeting mid-transition starts from the current animated value with the full duration") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);

        t.props(box, R"({"opacity":0.2})");
        const TransitionEntry *tr = transitionOf(box, AnimatableProp::Opacity);
        REQUIRE(tr != nullptr);
        CHECK(tr->from.scalar == doctest::Approx(0.5f));
        CHECK(tr->durationMs == doctest::Approx(100.0));
    }

    TEST_CASE("transition: the delay phase keeps showing the old value") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":1,"transition":"opacity 100ms linear 50ms"})");
        t.props(box, R"({"opacity":0})");

        t.tick(10.0);
        CHECK(box->paint.opacity == doctest::Approx(1.0f));

        t.tick(100.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: a delayed layout transition keeps the old size during the delay") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":0,"height":10,"transition":"width 100ms linear 50ms"})");
        t.settle();
        t.props(box, R"({"width":100})");

        t.tick(10.0);
        t.settle();

        CHECK(box->layout.w == doctest::Approx(0.0f));
    }

    TEST_CASE("transition: a negative delay starts part-way through") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear -50ms"})");
        t.props(box, R"({"opacity":1})");
        t.tick(0.0);

        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: removing the property from transition-property jumps to the end") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);
        t.events();

        t.props(box, R"({"transition":"transform 100ms"})");

        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        CHECK(transitionOf(box, AnimatableProp::Opacity) == nullptr);
        CHECK(t.events() == std::vector<std::string>{"transitioncancel:opacity@50"});
    }

    TEST_CASE("transition: reversing mid-way uses the shortened duration") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(25.0);
        REQUIRE(box->paint.opacity == doctest::Approx(0.25f));

        t.props(box, R"({"opacity":0})");
        const TransitionEntry *tr = transitionOf(box, AnimatableProp::Opacity);
        REQUIRE(tr != nullptr);
        CHECK(tr->durationMs == doctest::Approx(25.0));
        CHECK(tr->reversingShorteningFactor == doctest::Approx(0.25));
        CHECK(tr->from.scalar == doctest::Approx(0.25f));

        t.tick(37.5);
        CHECK(box->paint.opacity == doctest::Approx(0.125f));

        t.props(box, R"({"opacity":1})");
        tr = transitionOf(box, AnimatableProp::Opacity);
        REQUIRE(tr != nullptr);
        CHECK(tr->reversingShorteningFactor == doctest::Approx(0.875));
        CHECK(tr->durationMs == doctest::Approx(87.5));
    }

    TEST_CASE("transition: reversal shortening scales a negative delay, not a positive one") {
        MotionTree t;
        auto *neg = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear -20ms"})");
        auto *pos = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear 20ms"})");
        t.props(neg, R"({"opacity":1})");
        t.props(pos, R"({"opacity":1})");
        t.tick(30.0);
        t.props(neg, R"({"opacity":0})");
        t.props(pos, R"({"opacity":0})");

        const TransitionEntry *negative = transitionOf(neg, AnimatableProp::Opacity);
        const TransitionEntry *positive = transitionOf(pos, AnimatableProp::Opacity);
        REQUIRE(negative != nullptr);
        REQUIRE(positive != nullptr);
        CHECK(negative->delayMs == doctest::Approx(-10.0));
        CHECK(positive->delayMs == doctest::Approx(20.0));
        CHECK(positive->durationMs == doctest::Approx(10.0));
    }

    TEST_CASE("transition: a running transition keeps going when the same value is set again") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);
        t.props(box, R"({"opacity":1})");
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        t.tick(75.0);
        CHECK(box->paint.opacity == doctest::Approx(0.75f));
    }

    TEST_CASE("transition: the motion duration scale shortens transitions, 0 jumps but still fires events") {
        MotionTree t;
        t.layout.setMotionDurationScale(0.5);
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(25.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        t.tick(50.0);
        CHECK(box->paint.opacity == doctest::Approx(1.0f));
        t.events();

        t.layout.setMotionDurationScale(0.0);
        t.at(100.0);
        t.props(box, R"({"opacity":0})");
        t.tick(100.0);
        CHECK(box->paint.opacity == doctest::Approx(0.0f));
        CHECK(t.events() == std::vector<std::string>{
                                "transitionrun:opacity@0", "transitionstart:opacity@0", "transitionend:opacity@0"
                            });
    }
}
