#include <doctest/doctest.h>

#include "text_span_fixture.h"

#include "layout/text_measure.h"
#include "layout/text_run_metrics.h"
#include "layout/text_style_of.h"

#include <yoga/Yoga.h>

#include <cmath>
#include <string>

namespace creact::test {
    TEST_CASE("text spans: bound spans measure in their own font and the line fits the tallest run") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({"fontSize":20,"color":"#ff0000"})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{span->handle, -1, 3, 5}}));
        t.settle();

        CHECK(span->parent == text);
        CHECK(span->paint.text.spanOwner == text);
        const TextStyle style = textStyleOf(text->paint);
        REQUIRE(style.runs.size() == 2);
        CHECK(style.runs[1].size == doctest::Approx(20.0f));
        REQUIRE(style.segments.size() == 2);
        CHECK(style.segments[0].end == 3);
        CHECK(style.segments[1].run == 1);

        CHECK(text->layout.w == doctest::Approx(400.0f));
        CHECK(text->layout.h == doctest::Approx(20.0f));
        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.lines[0].baseline == doctest::Approx(16.0f));
        CHECK(r.longestLine == doctest::Approx(32.5f));

        CHECK(span->layout.x == doctest::Approx(text->layout.x + 12.5f));
        CHECK(span->layout.w == doctest::Approx(20.0f));
        CHECK(span->layout.y == doctest::Approx(text->layout.y));
        CHECK(span->layout.h == doctest::Approx(20.0f));
    }

    TEST_CASE("text spans: span boxes follow the text node's position, alignment, padding and text") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *above = t.add(t.root, R"({"height":10})");
        PrimitiveNode *span = t.add(nullptr, R"({"fontSize":20})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{span->handle, -1, 3, 5}}));
        t.settle();
        REQUIRE(span->layout.x == doctest::Approx(12.5f));
        REQUIRE(span->layout.y == doctest::Approx(10.0f));

        t.props(above, R"({"height":30})");
        t.settle();
        CHECK(span->layout.y == doctest::Approx(30.0f));

        t.props(text, R"({"textAlign":"right"})");
        t.settle();
        CHECK(span->layout.x == doctest::Approx(400.0f - 20.0f));

        t.props(text, R"({"paddingRight":40})");
        t.settle();
        CHECK(span->layout.x == doctest::Approx(360.0f - 20.0f));

        t.props(text, R"({"text":"ab cde","textRuns":")" + runsOf({{span->handle, -1, 3, 6}}) + "\"}");
        bind(t, text);
        t.settle();
        CHECK(span->layout.w == doctest::Approx(30.0f));
        CHECK(span->layout.x == doctest::Approx(360.0f - 30.0f));
    }

    TEST_CASE("text spans: lines wrap across run boundaries, never inside a word") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({"fontSize":20})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"xx abcd","fontSize":10,"width":30})",
                                    runsOf({{span->handle, -1, 5, 7}}));
        t.settle();

        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.chars[r.lines[1].first].cp == 'a');
        CHECK(r.lines[1].contentEnd == r.chars.size());
        CHECK(r.lines[0].height == doctest::Approx(10.0f));
        CHECK(r.lines[1].height == doctest::Approx(20.0f));
        CHECK(r.lines[1].top == doctest::Approx(10.0f));
        CHECK(text->layout.h == doctest::Approx(30.0f));
    }

    TEST_CASE("text spans: vertical-align shifts a run's baseline and grows the line box") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *sup = t.add(nullptr, R"({"verticalAlign":"super"})", PrimitiveType::Text);
        PrimitiveNode *sub = t.add(nullptr, R"({"verticalAlign":"sub"})", PrimitiveType::Text);
        PrimitiveNode *top = t.add(nullptr, R"({"verticalAlign":"top","fontSize":30})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"x2 y2","fontSize":10})",
                                    runsOf({{sup->handle, -1, 1, 2}, {sub->handle, -1, 4, 5}}));
        PrimitiveNode *topped = owner(t, R"({"text":"ab","fontSize":10})", runsOf({{top->handle, -1, 1, 2}}));
        t.settle();

        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 1);
        const float raise = 10.0f / 3.0f + 1.0f;
        const float drop = 10.0f / 5.0f + 1.0f;
        CHECK(r.lines[0].height == doctest::Approx(8.0f + raise + 2.0f + drop));
        CHECK(r.lines[0].baseline == doctest::Approx(8.0f + raise));
        CHECK(textRunBaseline(r, r.lines[0], 1) == doctest::Approx(8.0f));
        CHECK(textRunBaseline(r, r.lines[0], 2) == doctest::Approx(8.0f + raise + drop));
        CHECK(std::fabs(text->layout.h - (8.0f + raise + 2.0f + drop)) <= 1.0f);

        const TextLayoutResult &q = laidOut(topped);
        REQUIRE(q.lines.size() == 1);
        CHECK(q.lines[0].height == doctest::Approx(30.0f));
        CHECK(textRunBaseline(q, q.lines[0], 1) == doctest::Approx(24.0f));
        CHECK(textRunBaseline(q, q.lines[0], 0) == doctest::Approx(8.0f));
    }

    TEST_CASE("text spans: the baseline of a text with runs is its first line's tallest baseline") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *big = t.add(nullptr, R"({"fontSize":40})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"AB cd ef","fontSize":10,"width":45,"paddingLeft":5,"paddingTop":3})",
                                    runsOf({{big->handle, -1, 0, 2}}));
        t.settle();

        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.lines[0].baseline == doctest::Approx(32.0f));
        CHECK(textBaseline(text->yoga, text->layout.w, text->layout.h) == doctest::Approx(3.0f + 32.0f));
    }

    TEST_CASE("text spans: a line separator (<br>) forces a line break in any white-space mode") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *br = t.add(nullptr, R"({})", PrimitiveType::Box);
        PrimitiveNode *text = owner(t, "{\"text\":\"ab \\u2028 cd\",\"fontSize\":10}",
                                    runsOf({{br->handle, -1, 3, 4}}));
        t.settle();

        const TextLayoutResult &r = laidOut(text);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.display == "ab\xE2\x80\xA8"
                           "cd");
        CHECK(text->layout.h == doctest::Approx(20.0f));
    }

    TEST_CASE("text spans: live updates re-measure the text node, paint changes need no relayout") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({"fontSize":20})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{span->handle, -1, 3, 5}}));
        t.settle();
        CHECK(text->layout.h == doctest::Approx(20.0f));

        t.props(span, R"({"fontSize":40})");
        t.settle();
        CHECK(text->layout.h == doctest::Approx(40.0f));
        CHECK(span->layout.w == doctest::Approx(40.0f));

        t.props(span, R"({"color":"#00ff00"})");
        t.settle();
        DrawList list;
        list.build(t.root, nullResolver, &f.glyphs, 1.0f);
        REQUIRE(list.texts().size() == 5);
        CHECK(sameColor(list.texts()[4], 0, 1, 0));

        t.props(text, R"({"text":"é cd!","textRuns":")" + runsOf({{span->handle, -1, 2, 4}}) + "\"}");
        bind(t, text);
        t.settle();
        const TextStyle style = textStyleOf(text->paint);
        REQUIRE(style.segments.size() == 3);
        CHECK(style.segments[0].end == 3);
        CHECK(style.segments[1].end == 5);

        t.props(text, R"({"textRuns":null})");
        CHECK(span->parent == nullptr);
        CHECK(span->paint.text.spanOwner == nullptr);
        CHECK(textStyleOf(text->paint).runs.empty());
    }

    TEST_CASE("text spans: a span with an empty range gets a zero box at the content origin") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10,"padding":5})",
                                    runsOf({{span->handle, -1, 2, 2}}));
        t.settle();

        CHECK(span->layout.x == doctest::Approx(text->layout.x + 5.0f));
        CHECK(span->layout.y == doctest::Approx(text->layout.y + 5.0f));
        CHECK(span->layout.w == doctest::Approx(0.0f));
        CHECK(span->layout.h == doctest::Approx(0.0f));
    }

    TEST_CASE("text spans: a span's own font size change re-measures the text node, a colour change does not") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *span = t.add(nullptr, R"({"fontSize":20})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"ab cd","fontSize":10})", runsOf({{span->handle, -1, 3, 5}}));
        t.settle();
        REQUIRE_FALSE(YGNodeIsDirty(text->yoga));

        t.props(span, R"({"color":"#00ff00"})");
        t.layout.resolveInheritance(t.root);
        CHECK_FALSE(YGNodeIsDirty(text->yoga));

        t.props(span, R"({"fontSize":30})");
        t.layout.resolveInheritance(t.root);
        CHECK(YGNodeIsDirty(text->yoga));
    }
}
