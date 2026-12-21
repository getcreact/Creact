#include <doctest/doctest.h>

#include "motion_fixture.h"

#include "layout/animation/animated_props.h"
#include "layout/animation/paint_interpolation.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        float tx(PrimitiveNode *n) {
            return n->paint.transform.resolved(n->layout.w, n->layout.h).tx;
        }
    }

    TEST_CASE("transition: a borderRadius transition keeps per-corner radii") {
        MotionTree t;
        auto *box = t.add(
            t.root, R"({"width":50,"height":50,"borderRadius":"0 10 0 10","transition":"border-radius 100ms linear"})");
        t.settle();
        t.props(box, R"({"borderRadius":"20 30 20 30"})");
        t.tick(50.0);

        CHECK(box->paint.borderRadiusTL == doctest::Approx(10.0f));
        CHECK(box->paint.borderRadiusTR == doctest::Approx(20.0f));
        CHECK(box->paint.borderRadiusBR == doctest::Approx(10.0f));
        CHECK(box->paint.borderRadiusBL == doctest::Approx(20.0f));
    }

    TEST_CASE("transition: a percentage translation interpolates its share of the size") {
        MotionTree t;
        auto *box = t.add(t.root, R"J({"width":100,"height":10,"transform":"translateX(0%)",)J"
                                  R"J("transition":"transform 100ms linear"})J");
        t.settle();
        t.props(box, R"J({"transform":"translateX(50%)"})J");
        t.tick(50.0);

        CHECK(box->paint.transform.resolved(100.0f, 10.0f).tx == doctest::Approx(25.0f));
    }

    TEST_CASE("transition: opacity and transform are paint-only (no layout pass)") {
        MotionTree t;
        auto *box = t.add(t.root,
                          R"({"width":10,"height":10,"opacity":0,"transition":"opacity 100ms, transform 100ms"})");
        t.settle();
        t.props(box, R"J({"opacity":1,"transform":"translateX(10px)"})J");
        t.settle();
        t.tick(50.0);

        CHECK_FALSE(t.layout.takeDirty());
        CHECK_FALSE(t.layout.takeInheritanceDirty());
    }

    TEST_CASE("transition: text colour needs only the inheritance pass") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"color":"#000000","transition":"color 100ms linear"})");
        t.settle();
        t.props(box, R"({"color":"#ffffff"})");
        t.settle();
        t.tick(50.0);

        CHECK_FALSE(t.layout.takeDirty());
        CHECK(t.layout.takeInheritanceDirty());
        CHECK(box->paint.textColor.r == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: colours interpolate with premultiplied alpha") {
        MotionTree t;
        auto *box = t.add(
            t.root, R"J({"backgroundColor":"rgba(255,255,255,0)","transition":"background-color 100ms linear"})J");
        t.props(box, R"J({"backgroundColor":"rgba(0,0,255,1)"})J");
        t.tick(50.0);

        CHECK(box->paint.background.r == doctest::Approx(0.0f));
        CHECK(box->paint.background.b == doctest::Approx(1.0f));
        CHECK(box->paint.background.a == doctest::Approx(0.5f));

        const Color mid = interpolateColor(Color{1, 0, 0, 1}, Color{0, 0, 1, 0.5f}, 0.5f);
        CHECK(mid.a == doctest::Approx(0.75f));
        CHECK(mid.r == doctest::Approx(0.5f / 0.75f));
        CHECK(mid.b == doctest::Approx(0.25f / 0.75f));
    }

    TEST_CASE("transition: border colours and widths per side animate") {
        MotionTree t;
        auto *box = t.add(t.root,
                          R"({"borderTopWidth":0,"borderTopColor":"#000000","transition":"border 100ms linear"})");
        t.props(box, R"({"borderTopWidth":10,"borderTopColor":"#ffffff"})");
        t.tick(50.0);

        CHECK(box->paint.borderTopW == doctest::Approx(5.0f));
        CHECK(box->paint.borderTopC.g == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: an unset side width starts from the border width and returns to unset at the end") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"borderWidth":2,"transition":"border-top-width 100ms linear"})");
        t.props(box, R"({"borderTopWidth":10})");
        t.tick(50.0);
        CHECK(box->paint.borderTopW == doctest::Approx(6.0f));

        t.tick(200.0);
        t.props(box, R"({"borderTopWidth":null})");
        t.tick(250.0);
        CHECK(box->paint.borderTopW == doctest::Approx(6.0f));

        t.tick(400.0);
        CHECK(box->paint.borderTopW == kUnsetSideWidth);
    }

    TEST_CASE("transition: box shadows interpolate, a missing shadow is a transparent zero shadow") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"boxShadow":"none","transition":"box-shadow 100ms linear"})");
        t.props(box, R"J({"boxShadow":"0px 10px 20px rgba(0,0,0,1)"})J");
        t.tick(50.0);

        const ShadowSpec &s = box->paint.decor().boxShadow[0];
        CHECK(s.present);
        CHECK(s.offsetY == doctest::Approx(5.0f));
        CHECK(s.blur == doctest::Approx(10.0f));
        CHECK(s.a == doctest::Approx(0.5f));
    }

    TEST_CASE("transition: rotate(0) -> rotate(180deg) turns through 90deg instead of collapsing") {
        MotionTree t;
        auto *box = t.add(t.root, R"J({"transform":"rotate(0deg)","transition":"transform 100ms linear"})J");
        t.props(box, R"J({"transform":"rotate(180deg)"})J");
        t.tick(50.0);

        CHECK(box->paint.transform.a == doctest::Approx(0.0f).epsilon(1e-5));
        CHECK(box->paint.transform.b == doctest::Approx(1.0f));
    }

    TEST_CASE("transition: the drawer slide translateX(-100%) -> none") {
        MotionTree t;
        auto *drawer = t.add(t.root, R"J({"width":300,"height":600,"transform":"translateX(-100%)",)J"
                                     R"J("transition":"transform 220ms cubic-bezier(.2,.8,.2,1)"})J");
        t.settle();
        REQUIRE(tx(drawer) == doctest::Approx(-300.0f));

        t.at(1000.0);
        t.props(drawer, R"({"transform":"none"})");
        t.tick(1000.0);
        CHECK(tx(drawer) == doctest::Approx(-300.0f));

        t.tick(1110.0);
        CHECK(tx(drawer) == doctest::Approx(-300.0f * (1.0f - 0.946079f)).epsilon(1e-3));

        t.tick(1220.0);
        CHECK(drawer->paint.transform.isIdentity());
        CHECK(t.events() ==
              std::vector<std::string>{
                  "transitionrun:transform@0", "transitionstart:transform@0", "transitionend:transform@220"
              });

        t.props(drawer, R"J({"transform":"translateX(-100%)"})J");
        t.tick(1500.0);
        CHECK(tx(drawer) == doctest::Approx(-300.0f));
        const auto events = t.events();
        REQUIRE(events.size() == 3);
        CHECK(events.back() == "transitionend:transform@220");
    }

    TEST_CASE("transition: individual translate / rotate / scale properties animate") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"width":100,"height":100,"translate":"none","rotate":"0deg","scale":"1",)"
                                  R"("transition":"translate 100ms linear, rotate 100ms linear, scale 100ms linear"})");
        t.settle();
        t.props(box, R"({"translate":"20px 10px","rotate":"90deg","scale":"3"})");
        t.tick(50.0);

        const TransformParts &p = box->paint.transformParts();
        CHECK(p.translateX.px == doctest::Approx(10.0f));
        CHECK(p.translateY.px == doctest::Approx(5.0f));
        CHECK(p.rotate == doctest::Approx(3.14159265f / 4.0f));
        CHECK(p.scaleX == doctest::Approx(2.0f));
    }
}
