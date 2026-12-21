#include "keyframe_fixtures.h"
#include "motion_fixture.h"

#include "render/primitive_node.h"
#include "render/style/animator.h"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("keyframe playback: a finished animation without fill-mode reverts to the base value") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.9,"animation":"fade 100ms linear"})");
        t.tick(50.0);
        REQUIRE(box->paint.opacity == doctest::Approx(0.1f));

        t.tick(200.0);
        CHECK(box->paint.opacity == doctest::Approx(0.9f));
    }

    TEST_CASE("keyframe playback: fill-mode forwards keeps the last keyframe, also across later style applies") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.9,"animation":"fade 100ms linear forwards"})");
        t.tick(200.0);
        CHECK(box->paint.opacity == doctest::Approx(0.2f));

        t.props(box, R"({"opacity":0.8})");
        CHECK(box->paint.opacity == doctest::Approx(0.2f));
    }

    TEST_CASE("keyframe playback: removing the animation restores the base value and fires animationcancel") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.9,"animation":"fade 100ms linear infinite"})");
        t.tick(50.0);
        REQUIRE(box->paint.opacity == doctest::Approx(0.1f));
        t.events();

        t.props(box, R"({"animation":null})");

        CHECK(box->paint.opacity == doctest::Approx(0.9f));
        CHECK(t.events() == std::vector<std::string>{"animationcancel:fade@50"});
    }

    TEST_CASE("keyframe playback: the delay phase shows the base value unless fill-mode is backwards") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *plain = t.add(t.root, R"({"opacity":0.9,"animation":"fade 100ms linear 1s"})");
        auto *back = t.add(t.root, R"({"opacity":0.9,"animation":"fade 100ms linear 1s backwards"})");
        t.tick(10.0);

        CHECK(plain->paint.opacity == doctest::Approx(0.9f));
        CHECK(back->paint.opacity == doctest::Approx(0.0f));
    }

    TEST_CASE("keyframe playback: a huge elapsed time does not overflow") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.9,"animation":"fade 1ms linear infinite"})");
        t.tick(1e300);

        CHECK(box->paint.opacity >= 0.0f);
        CHECK(box->paint.opacity <= 0.2f);
    }

    TEST_CASE("keyframe playback: alternate plays the second iteration backwards") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"animation":"slide 100ms linear 2 alternate"})");
        t.tick(25.0);
        CHECK(box->paint.transform.tx == doctest::Approx(25.0f));
        t.tick(125.0);
        CHECK(box->paint.transform.tx == doctest::Approx(75.0f));
    }

    TEST_CASE("keyframe playback: play-state paused freezes and resuming continues from there") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"animation":"slide 100ms linear"})");
        t.tick(40.0);
        t.props(box, R"({"animation":"slide 100ms linear paused"})");
        t.tick(80.0);
        CHECK(box->paint.transform.tx == doctest::Approx(40.0f));

        t.at(500.0);
        t.props(box, R"({"animation":"slide 100ms linear running"})");
        t.tick(510.0);
        CHECK(box->paint.transform.tx == doctest::Approx(50.0f));
    }

    TEST_CASE("keyframe playback: changing the duration of a running animation keeps it going, matched by name") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"animation":"slide 100ms linear"})");
        t.tick(50.0);
        t.events();
        t.props(box, R"({"animation":"slide 200ms linear"})");
        t.tick(50.0);
        CHECK(box->paint.transform.tx == doctest::Approx(25.0f));
        CHECK(t.events().empty());
    }

    TEST_CASE("keyframe playback: an unknown keyframes name does nothing and fires nothing") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.5,"animation":"missing 100ms"})");
        t.tick(50.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
        CHECK(t.events().empty());
    }

    TEST_CASE("keyframe playback: the motion duration scale applies to animations") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        t.layout.setMotionDurationScale(0.5);
        auto *box = t.add(t.root, R"({"animation":"slide 100ms linear"})");
        t.tick(25.0);
        CHECK(box->paint.transform.tx == doctest::Approx(50.0f));
    }

    TEST_CASE("keyframe playback: animationName and animationDuration longhands drive an animation") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(
            t.root, R"({"animationName":"slide","animationDuration":"100ms","animationTimingFunction":"linear"})");
        t.tick(50.0);
        CHECK(box->paint.transform.tx == doctest::Approx(50.0f));
    }

    TEST_CASE("keyframe playback: a finished fill-forwards animation shows again after another animation reverts") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(R"json({
  "fadeIn": [
    { "offset": 0, "props": { "opacity": 0 } },
    { "offset": 1, "props": { "opacity": 1 } }
  ],
  "pulse": [
    { "offset": 0, "props": { "opacity": 0.5 } },
    { "offset": 1, "props": { "opacity": 0.8 } }
  ]
})json"));
        PrimitiveNode *n = f.add(f.root,
                                 R"J({"opacity":0,"animation":"fadeIn 1000ms linear forwards, pulse 2000ms linear"})J");
        for (const double ms: {500.0, 1100.0, 1500.0, 2100.0}) f.tick(ms);

        CHECK(n->paint.opacity == doctest::Approx(1.0f));
    }

    TEST_CASE("keyframe playback: an unrelated prop update keeps the base, a changed base value is re-read") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(kSampleKeyframes));
        PrimitiveNode *n = f.add(f.root, R"J({"opacity":0.6,"width":10,"animation":"to-only 100ms linear"})J");
        f.tick(10.0);
        const AnimatedValue *values = n->animator->animations.front().base.values.data();

        f.props(n, R"({"width":20})");
        CHECK(n->animator->animations.front().base.values.data() == values);

        f.props(n, R"({"opacity":1})");
        CHECK(n->animator->animations.front().base.values.front().scalar == doctest::Approx(1.0f));
    }
}
