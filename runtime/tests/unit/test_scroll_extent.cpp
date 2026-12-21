#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "scroller_builders.h"

#include "input/router/scroll.h"
#include "layout/scroll_extent.h"

namespace creact::test {
    namespace {
        constexpr const char *kRowOnlyX =
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflowX":"auto","overflowY":"hidden"})";

        PrimitiveNode *scrollerWith(LayoutTree &t, const char *containerJson, const char *childJson) {
            PrimitiveNode *s = t.add(t.root, containerJson);
            t.add(s, childJson);
            t.settle();

            return s;
        }
    }

    TEST_CASE("scroll extent: content height includes the container's bottom padding") {
        LayoutTree t;
        const PrimitiveNode *s = scrollerWith(t, R"({"height":100,"overflow":"scroll","paddingBottom":20})",
                                              R"({"height":200})");

        CHECK(s->layout.contentH == doctest::Approx(220.0f));
    }

    TEST_CASE("scroll extent: content height includes the last child's bottom margin") {
        LayoutTree t;
        const PrimitiveNode *s = scrollerWith(t, R"({"height":100,"overflow":"scroll"})",
                                              R"({"height":200,"marginBottom":15})");

        CHECK(s->layout.contentH == doctest::Approx(215.0f));
    }

    TEST_CASE("scroll extent: content width includes the right padding and the last child's right margin") {
        LayoutTree t;
        const PrimitiveNode *s = scrollerWith(
            t,
            R"({"width":200,"height":100,"display":"flex","flexDirection":"row","overflow":"scroll","paddingRight":20,"boxSizing":"border-box"})",
            R"({"width":300,"height":50,"flexShrink":0,"marginRight":15})");

        CHECK(s->layout.contentW == doctest::Approx(335.0f));
        CHECK(maxScrollX(s) == doctest::Approx(135.0f));
    }

    TEST_CASE("scroll extent: content size includes a grandchild overflowing a visible child, not a clipping one") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        PrimitiveNode *wrapper = t.add(s, R"({"width":100,"height":50,"flexShrink":0})");
        t.add(wrapper, R"({"width":400,"height":300,"flexShrink":0})");
        t.settle();

        CHECK(s->layout.contentW == doctest::Approx(400.0f));
        CHECK(s->layout.contentH == doctest::Approx(300.0f));

        t.props(wrapper, R"({"overflow":"hidden"})");
        t.settle();
        CHECK(s->layout.contentW == doctest::Approx(100.0f));
        CHECK(s->layout.contentH == doctest::Approx(50.0f));
    }

    TEST_CASE("scroll extent: content size counts the children of a display contents child") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        PrimitiveNode *group = t.add(s, R"({"display":"contents"})");
        t.add(group, R"({"width":300,"height":250,"flexShrink":0,"marginBottom":10})");
        t.settle();

        CHECK(s->layout.contentW == doctest::Approx(300.0f));
        CHECK(s->layout.contentH == doctest::Approx(260.0f));
    }

    TEST_CASE("scroll extent: scroll content that fits sideways scrolls only vertically") {
        LayoutTree t;
        PrimitiveNode *s = scrollerWith(t, kScroller, R"({"height":300})");

        CHECK(maxScrollX(s) == 0.0f);
        CHECK(maxScrollY(s) == doctest::Approx(200.0f));

        s->layout.scrollX = 50.0f;
        clampScroll(s);
        CHECK(s->layout.scrollX == 0.0f);
    }

    TEST_CASE("scroll extent: the x offset clamps to the content, and a hidden axis never scrolls") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, kRowOnlyX);
        addChildren(t, s, kColumn, 3);
        t.settle();
        REQUIRE(s->layout.contentW == doctest::Approx(450.0f));

        s->layout.scrollX = 999.0f;
        s->layout.scrollY = 30.0f;
        clampScroll(s);

        CHECK(s->layout.scrollX == doctest::Approx(250.0f));
        CHECK(s->layout.scrollY == 0.0f);
        CHECK(maxScrollY(s) == 0.0f);
    }

    TEST_CASE("scroll extent: scroll by moves and clamps both axes and reports when nothing moved") {
        LayoutTree t;
        PrimitiveNode *s = scrollerWith(t, kScroller, R"({"width":450,"height":400,"flexShrink":0})");

        CHECK(scrollBy(s, 100.0f, 50.0f));
        CHECK(s->layout.scrollX == doctest::Approx(100.0f));
        CHECK(s->layout.scrollY == doctest::Approx(50.0f));

        CHECK(scrollBy(s, 1000.0f, -1000.0f));
        CHECK(s->layout.scrollX == doctest::Approx(250.0f));
        CHECK(s->layout.scrollY == 0.0f);
        CHECK_FALSE(scrollBy(s, 10.0f, -10.0f));
    }
}
