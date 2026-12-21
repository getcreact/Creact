#include <doctest/doctest.h>

#include "router_harness.h"
#include "text_span_fixture.h"

#include "input/hit_test.h"
#include "layout/text_span_geometry.h"
#include "layout/text_spans.h"

#include <vector>

namespace creact::test {
    TEST_CASE("text spans: hit testing finds the run's span, client rects follow its lines") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *link = t.add(nullptr, R"({"color":"#0000ff"})", PrimitiveType::Box);
        PrimitiveNode *ghost = t.add(nullptr, R"({"pointerEvents":"none"})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd ef gh","fontSize":10,"width":30})",
                                    runsOf({{link->handle, -1, 3, 8}, {ghost->handle, 0, 6, 8}}));
        t.settle();

        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 2);
        CHECK(textSpanAt(*text, 2.0f, 5.0f) == nullptr);
        CHECK(textSpanAt(*text, 16.0f, 5.0f) == link);
        CHECK(textSpanAt(*text, 2.0f, 15.0f) == link);
        CHECK(textSpanAt(*text, 20.0f, 15.0f) == nullptr);
        CHECK(hitTest(t.root, 16.0f, 5.0f) == link);
        CHECK(hitTest(t.root, 2.0f, 5.0f) == text);
        CHECK(hitTest(t.root, 28.0f, 5.0f) == text);

        const std::vector<TextSpanRect> rects = textSpanRects(*link);
        REQUIRE(rects.size() == 2);
        CHECK(rects[0].x == doctest::Approx(12.5f));
        CHECK(rects[0].w == doctest::Approx(10.0f));
        CHECK(rects[1].x == doctest::Approx(0.0f));
        CHECK(rects[1].y == doctest::Approx(10.0f));
        CHECK(rects[1].w == doctest::Approx(10.0f));
        CHECK(link->layout.w == doctest::Approx(22.5f));
        CHECK(link->layout.h == doctest::Approx(20.0f));

        CHECK(textSpanNodesBelow(text).size() == 2);
        const std::vector<PrimitiveNode *> below = textSpanNodesBelow(link);
        REQUIRE(below.size() == 1);
        CHECK(below[0] == ghost);
    }

    TEST_CASE("text spans: a click on a run fires on its span and bubbles through the text node") {
        RouterHarness h;
        SpanFixture f(h.tree.layout);
        PrimitiveNode *span = h.tree.add(nullptr, R"({"fontSize":20,"cursor":"pointer"})", PrimitiveType::Text);
        PrimitiveNode *text = h.tree.add(
            h.tree.root, R"({"text":"ab cd","fontSize":10,"textRuns":")" + runsOf({{span->handle, -1, 3, 5}}) + "\"}",
            PrimitiveType::Text);
        bind(h.tree, text);
        h.tree.settle();

        h.send(pointerMove(20.0f, 10.0f));
        h.tick();
        CHECK(h.saw(span->handle, "pointerEnter"));
        CHECK(h.saw(text->handle, "pointerEnter"));

        h.clear();
        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 20.0f, 10.0f));
        h.send(pointerAt(CREACT_EVENT_POINTER_UP, 20.0f, 10.0f));
        CHECK(h.saw(span->handle, "click"));
        CHECK(h.saw(text->handle, "click"));
        CHECK(h.saw(h.tree.root->handle, "click"));

        h.clear();
        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 3.0f, 10.0f));
        h.send(pointerAt(CREACT_EVENT_POINTER_UP, 3.0f, 10.0f));
        CHECK_FALSE(h.saw(span->handle, "click"));
        CHECK(h.saw(text->handle, "click"));
    }

    TEST_CASE("text spans: hit testing skips a chain of spans that all ignore pointer events") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *outer = t.add(nullptr, R"({"pointerEvents":"none"})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({"pointerEvents":"none"})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10})",
                                    runsOf({{outer->handle, -1, 3, 5}, {inner->handle, 0, 3, 4}}));
        t.settle();

        CHECK(textSpanAt(*text, 13.0f, 5.0f) == nullptr);
        CHECK(textSpanAt(*text, 18.0f, 5.0f) == nullptr);
        CHECK(hitTest(t.root, 13.0f, 5.0f) == text);
    }

    TEST_CASE("text spans: a span wrapping over three lines has one client rect per line") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd ef gh","fontSize":10,"width":15})",
                                    runsOf({{span->handle, -1, 3, 11}}));
        t.settle();

        REQUIRE(laidOut(text).lines.size() == 4);
        const std::vector<TextSpanRect> rects = textSpanRects(*span);
        REQUIRE(rects.size() == 3);
        for (size_t i = 0; i < rects.size(); ++i) {
            CHECK(rects[i].x == doctest::Approx(text->layout.x));
            CHECK(rects[i].y == doctest::Approx(text->layout.y + 10.0f * float(i + 1)));
            CHECK(rects[i].w == doctest::Approx(10.0f));
        }

        CHECK(span->layout.y == doctest::Approx(text->layout.y + 10.0f));
        CHECK(span->layout.h == doctest::Approx(30.0f));
    }
}
