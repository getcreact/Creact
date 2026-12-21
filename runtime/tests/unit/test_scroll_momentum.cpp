#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "scroller_builders.h"

#include "layout/scroll_extent.h"

#include <cmath>

namespace creact::test {
    namespace {
        constexpr float kFrameSeconds = 1.0f / 60.0f;
        constexpr float kLongFrameSeconds = 0.25f;

        PrimitiveNode *rowScroller(LayoutTree &t) {
            PrimitiveNode *s = t.add(t.root, kRowScroller);
            addChildren(t, s, kColumn, 3);
            t.settle();

            return s;
        }

        float worstOffsetOverLongFrames(LayoutTree &t, const float &offset) {
            float worst = 0.0f;
            for (int i = 0; i < 60; ++i) {
                t.layout.tickScrollMomentum(kLongFrameSeconds);
                worst = std::fmax(worst, std::fabs(offset));
            }

            return worst;
        }
    }

    TEST_CASE("scroll momentum: the overscroll spring settles even with a long frame") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"height":100,"overflow":"scroll"})");
        t.add(s, R"({"height":300})");
        t.settle();
        s->layout.scrollY = -40.0f;

        const float worst = worstOffsetOverLongFrames(t, s->layout.scrollY);

        CHECK(std::isfinite(s->layout.scrollY));
        CHECK(worst <= 40.0f);
        CHECK(s->layout.scrollY == doctest::Approx(0.0f));
    }

    TEST_CASE("scroll momentum: the horizontal overscroll spring settles even with a long frame") {
        LayoutTree t;
        PrimitiveNode *s = rowScroller(t);
        s->layout.scrollX = -40.0f;

        const float worst = worstOffsetOverLongFrames(t, s->layout.scrollX);

        CHECK(std::isfinite(s->layout.scrollX));
        CHECK(worst <= 40.0f);
        CHECK(s->layout.scrollX == doctest::Approx(0.0f));
    }

    TEST_CASE("scroll momentum: horizontal momentum coasts to a stop inside the range") {
        LayoutTree t;
        PrimitiveNode *s = rowScroller(t);
        s->layout.scrollVelocityX = 900.0f;

        bool active = true;
        for (int i = 0; i < 600 && active; ++i) active = t.layout.tickScrollMomentum(kFrameSeconds);

        CHECK_FALSE(active);
        CHECK(s->layout.scrollX > 0.0f);
        CHECK(s->layout.scrollX <= maxScrollX(s) + 0.5f);
        CHECK(s->layout.scrollVelocityX == 0.0f);
        CHECK(s->layout.scrollY == 0.0f);
    }

    TEST_CASE("scroll momentum: momentum past the right edge springs back into range") {
        LayoutTree t;
        PrimitiveNode *s = rowScroller(t);
        s->layout.scrollX = maxScrollX(s) - 5.0f;
        s->layout.scrollVelocityX = 3000.0f;
        s->scroll.editMotion().elasticX = true;

        float furthest = 0.0f;
        for (int i = 0; i < 600; ++i) {
            t.layout.tickScrollMomentum(kFrameSeconds);
            furthest = std::fmax(furthest, s->layout.scrollX);
        }

        CHECK(furthest > maxScrollX(s));
        CHECK(s->layout.scrollX <= maxScrollX(s));
        CHECK(s->layout.scrollX > maxScrollX(s) - 10.0f);
        CHECK(s->layout.scrollVelocityX == 0.0f);
    }

    TEST_CASE("scroll momentum: a fling into the end stops asking for frames once it rests there") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll","scrollbarWidth":"none"})");
        t.add(s, R"({"height":2000,"flexShrink":0})");
        t.settle();
        s->layout.scrollY = 1890.0f;
        s->layout.scrollVelocity = 3000.0f;

        t.layout.tickScrollMomentum(kFrameSeconds);
        REQUIRE(s->layout.scrollY == doctest::Approx(1900.0f));

        CHECK_FALSE(t.layout.tickScrollMomentum(kFrameSeconds));
    }
}
