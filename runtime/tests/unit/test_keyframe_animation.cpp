#include "keyframe_fixtures.h"
#include "motion_fixture.h"

#include "layout/animation/animated_props.h"
#include "render/primitive_node.h"
#include "render/style/animation/transition_spec.h"

#include <yoga/Yoga.h>
#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("keyframe animation: a non-transform string prop leaves the transform alone") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(R"json({
  "mute": [
    { "offset": 0, "props": { "pointerEvents": "none" } },
    { "offset": 1, "props": { "pointerEvents": "none" } }
  ]
})json"));

        PrimitiveNode *n = f.add(
            f.root, R"J({"width":100,"height":100,"transform":"translateX(40px)","animation":"mute 100ms linear"})J");
        REQUIRE(n->paint.transform.tx == doctest::Approx(40.0f));
        f.tick(50.0);

        CHECK(n->paint.transform.tx == doctest::Approx(40.0f));
        CHECK(n->pointerEventsNone);
    }

    TEST_CASE("keyframe animation: a transform pair interpolates, percentages against the node's size") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(R"json({
  "pct": [
    { "offset": 0, "props": { "transform": "translateX(20px)" } },
    { "offset": 1, "props": { "transform": "translateX(-50%)" } }
  ]
})json"));
        PrimitiveNode *n = f.add(f.root, R"({"width":80,"height":100,"animation":"pct 100ms linear"})");
        f.tick(50.0);

        CHECK(n->paint.transform.resolved(80.0f, 100.0f).tx == doctest::Approx(-10.0f));
    }

    TEST_CASE("keyframe animation: rotate keyframes spin through the full turn") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"animation":"spin 100ms linear infinite"})");
        t.tick(50.0);
        CHECK(box->paint.transform.a == doctest::Approx(-1.0f));
        t.tick(75.0);
        CHECK(box->paint.transform.b == doctest::Approx(-1.0f));
    }

    TEST_CASE("keyframe animation: several animations run at once, later ones win on the same property") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(
            t.root,
            R"({"width":10,"height":10,"animation":"fade 100ms linear, slide 100ms linear, to-only 100ms linear"})");
        t.tick(50.0);
        CHECK(box->paint.transform.tx == doctest::Approx(50.0f));
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("keyframe animation: a keyframe without 0% starts from the element's own value") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"opacity":0.8,"animation":"to-only 100ms linear"})");
        t.tick(50.0);
        CHECK(box->paint.opacity == doctest::Approx(0.4f));
    }

    TEST_CASE("keyframe animation: a track with only a 50% keyframe starts and ends at the element's own value") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(R"json({ "mid": [ { "offset": 0.5, "props": { "opacity": 0 } } ] })json"));
        auto *box = t.add(t.root, R"({"opacity":0.8,"animation":"mid 100ms linear"})");
        t.tick(25.0);
        CHECK(box->paint.opacity == doctest::Approx(0.4f));
        t.tick(75.0);
        CHECK(box->paint.opacity == doctest::Approx(0.4f));
    }

    TEST_CASE("keyframe animation: other style keys blend numbers and flip anything else at 50%") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(R"json({
  "raw": [
    { "offset": 0, "props": { "zIndex": 0, "pointerEvents": "auto" } },
    { "offset": 1, "props": { "zIndex": 10, "pointerEvents": "none" } }
  ]
})json"));
        auto *box = t.add(t.root, R"({"animation":"raw 100ms linear"})");
        t.tick(40.0);
        CHECK(box->paint.zIndex == 4);
        CHECK_FALSE(box->pointerEventsNone);

        t.tick(60.0);
        CHECK(box->pointerEventsNone);
    }

    TEST_CASE("keyframe animation: two values that cannot interpolate flip at 50%") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(R"json({
  "toAuto": [
    { "offset": 0, "props": { "width": 100 } },
    { "offset": 1, "props": { "width": "auto" } }
  ]
})json"));
        auto *box = t.add(t.root, R"({"height":10,"animation":"toAuto 100ms linear"})");
        t.tick(40.0);
        CHECK(YGNodeStyleGetWidth(box->yoga).unit == YGUnitPoint);
        CHECK(YGNodeStyleGetWidth(box->yoga).value == doctest::Approx(100.0f));

        t.tick(60.0);
        CHECK(YGNodeStyleGetWidth(box->yoga).unit == YGUnitAuto);
    }

    TEST_CASE("keyframe animation: a keyframe's steps() honours the before flag during a backwards delay") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(R"json({
  "jump": [
    { "offset": 0, "props": { "opacity": 0, "animationTimingFunction": "steps(2, jump-start)" } },
    { "offset": 1, "props": { "opacity": 1 } }
  ]
})json"));
        auto *box = t.add(t.root, R"({"opacity":0.9,"animation":"jump 100ms linear 1s backwards"})");
        t.tick(10.0);
        CHECK(box->paint.opacity == doctest::Approx(0.0f));

        t.tick(1000.0);
        CHECK(box->paint.opacity == doctest::Approx(0.5f));
    }

    TEST_CASE("keyframe animation: the timing function applies per keyframe segment, a keyframe's own overrides it") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"animation":"eased 100ms linear"})");
        t.tick(20.0);
        CHECK(box->paint.opacity == doctest::Approx(0.0f));
        t.tick(30.0);
        CHECK(box->paint.opacity == doctest::Approx(0.25f));
        t.tick(75.0);
        CHECK(box->paint.opacity == doctest::Approx(0.75f));
    }

    TEST_CASE("keyframe animation: layout properties animate in keyframes and mark the layout dirty") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        auto *box = t.add(t.root, R"({"width":50,"height":10,"animation":"grow 100ms linear"})");
        t.settle();
        t.tick(50.0);
        CHECK(t.layout.takeDirty());
        t.settle();
        CHECK(box->layout.w == doctest::Approx(50.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::MarginTop).scalar == doctest::Approx(10.0f));

        t.tick(150.0);
        t.settle();
        CHECK(box->layout.w == doctest::Approx(50.0f));
        CHECK(readAnimatedProp(box, AnimatableProp::Width).scalar == doctest::Approx(50.0f));
    }

    TEST_CASE("keyframe animation: opacity keyframes are paint-only") {
        MotionTree t;
        REQUIRE(t.loadKeyframes(kSampleKeyframes));
        t.add(t.root, R"({"animation":"fade 100ms linear"})");
        t.settle();
        t.tick(50.0);
        CHECK_FALSE(t.layout.takeDirty());
    }

    TEST_CASE("keyframe animation: a scroller whose overflow a keyframe changed leaves momentum ticking when detached") {
        MotionTree f;
        REQUIRE(f.loadKeyframes(R"json({
  "collapse": [
    { "offset": 1, "props": { "overflow": "hidden" } }
  ]
})json"));
        PrimitiveNode *n = f.add(
            f.root, R"J({"width":100,"height":100,"overflow":"auto","animation":"collapse 100ms linear forwards"})J");
        f.settle();
        f.tick(200.0);
        REQUIRE(n->overflow != OverflowMode::Scroll);

        f.layout.detach(n);
        n->scroll.editMotion().idleSeconds = 0.0f;
        f.layout.tickScrollMomentum(0.1f);

        CHECK(n->scroll.motion().idleSeconds == 0.0f);
    }
}
