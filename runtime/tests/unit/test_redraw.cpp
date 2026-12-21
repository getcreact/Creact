#include <doctest/doctest.h>

#include "layout_fixture.h"

#include <yoga/Yoga.h>

namespace creact::test {
    namespace {
        constexpr float kFrameSeconds = 1.0f / 60.0f;
    }

    TEST_CASE("redraw: a paint-only change asks for a redraw but leaves the geometry settled") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root, R"({"width":100,"height":100,"backgroundColor":"#ff0000"})");
        f.settle();
        REQUIRE_FALSE(f.layout.isDirty());

        f.props(box, R"({"backgroundColor":"#00ff00","opacity":0.5,"borderColor":"#0000ff","zIndex":2})");
        CHECK(f.layout.isDirty());
        CHECK(box->dirtyPaint);
        CHECK_FALSE(f.layout.isGeometryStale());

        f.props(box, R"({"width":120})");
        CHECK(f.layout.isGeometryStale());
    }

    TEST_CASE("redraw: a settled tree reports no animation, no momentum and no dirt") {
        LayoutTree f;
        f.add(f.root, R"({"width":50,"height":50,"backgroundColor":"#123456"})");
        f.settle();

        for (int frame = 0; frame < 3; ++frame) {
            CHECK_FALSE(f.layout.tickAnimations(1000.0 + frame * 16.0));
            CHECK_FALSE(f.layout.tickScrollMomentum(kFrameSeconds));
            CHECK_FALSE(f.layout.isDirty());
        }
    }

    TEST_CASE("redraw: a transition reports its running and finishing frames, then goes quiet") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root);
        f.props(box, R"({"width":50,"height":50,"backgroundColor":"#000000",)"
                     R"("transition":"background-color 100ms linear"})");
        f.settle();
        f.props(box, R"({"width":50,"height":50,"backgroundColor":"#ffffff",)"
                     R"("transition":"background-color 100ms linear"})");
        f.layout.takeDirty();

        CHECK(f.layout.tickAnimations(0.0));
        CHECK(f.layout.tickAnimations(1.0e9));
        CHECK_FALSE(f.layout.tickAnimations(2.0e9));
    }

    TEST_CASE("redraw: scroll momentum moves the scroller and reports the frame that settles it") {
        LayoutTree f;
        PrimitiveNode *scroller = f.add(f.root, R"({"width":100,"height":100,"overflow":"scroll"})");
        f.add(scroller, R"({"width":100,"height":1000})");
        f.settle();

        scroller->layout.contentH = 1000.0f;
        scroller->layout.h = 100.0f;
        scroller->layout.scrollY = 10.0f;
        scroller->layout.scrollVelocity = 4.5f;

        CHECK(f.layout.tickScrollMomentum(kFrameSeconds));
        CHECK(scroller->layout.scrollY != doctest::Approx(10.0f));
        CHECK_FALSE(f.layout.tickScrollMomentum(kFrameSeconds));
    }

    TEST_CASE("redraw: a colour change on text does not re-measure it") {
        LayoutTree f;
        PrimitiveNode *text = f.add(f.root, R"({"text":"hello","color":"#000000"})", PrimitiveType::Text);
        f.settle();
        REQUIRE_FALSE(YGNodeIsDirty(text->yoga));

        f.props(text, R"({"color":"#ff0000"})");
        CHECK_FALSE(YGNodeIsDirty(text->yoga));
        CHECK_FALSE(f.layout.isGeometryStale());

        f.props(text, R"({"fontSize":30})");
        CHECK(YGNodeIsDirty(text->yoga));
    }

    TEST_CASE("redraw: a transform change needs layout only while a fixed or absolute node may depend on it") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root, R"({"width":100,"height":100})");
        f.settle();
        f.props(box, R"J({"transform":"scale(2)"})J");
        CHECK_FALSE(f.layout.isGeometryStale());

        f.add(box, R"({"position":"fixed","top":0})");
        f.settle();
        f.props(box, R"({"transform":"none"})");
        CHECK(f.layout.isGeometryStale());
    }

    TEST_CASE("redraw: switching to a class that only paints leaves the geometry settled") {
        LayoutTree f;
        REQUIRE(f.loadStyles(R"({"calm":{"backgroundColor":"#000000"},"loud":{"backgroundColor":"#ff0000"},)"
                             R"("wide":{"width":300}})"));
        PrimitiveNode *box = f.add(f.root, R"({"width":100,"height":100,"className":"calm"})");
        f.settle();

        f.props(box, R"({"className":"loud"})");
        CHECK_FALSE(f.layout.isGeometryStale());

        f.props(box, R"({"className":"wide"})");
        CHECK(f.layout.isGeometryStale());
    }

    TEST_CASE("redraw: calculate-if-stale lays out after a tree change and skips a settled tree") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root, R"({"width":100,"height":100})");
        f.layout.calculateIfStale(f.root, 400.0f, 300.0f);
        REQUIRE(box->layout.w == doctest::Approx(100.0f));

        box->layout.w = 1.0f;
        f.props(box, R"({"backgroundColor":"#00ff00"})");
        f.layout.calculateIfStale(f.root, 400.0f, 300.0f);
        CHECK(box->layout.w == doctest::Approx(1.0f));

        f.add(f.root, R"({"width":10,"height":10})");
        f.layout.calculateIfStale(f.root, 400.0f, 300.0f);
        CHECK(box->layout.w == doctest::Approx(100.0f));
    }
}
