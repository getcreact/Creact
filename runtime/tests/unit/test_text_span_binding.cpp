#include <doctest/doctest.h>

#include "buffered_log.h"
#include "text_span_fixture.h"

#include "diagnostics/log.h"
#include "layout/text_spans.h"
#include "layout/text_style_of.h"

#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("text spans: a span inherits from the text node and decorations propagate into it") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *outer = t.add(nullptr, R"({"fontStyle":"italic"})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({"color":"#0000ff"})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t,
                                    R"({"text":"a bc d","color":"#00ff00","fontWeight":700,"fontSize":10,)"
                                    R"("textDecorationLine":"underline"})",
                                    runsOf({{outer->handle, -1, 2, 4}, {inner->handle, 0, 3, 4}}));
        t.settle();

        CHECK(inner->parent == outer);
        CHECK(outer->parent == text);
        CHECK(outer->paint.textColor.g == doctest::Approx(1.0f));
        CHECK(outer->paint.fontWeight == 700);
        CHECK(inner->paint.text.fontStyle == FontSlant::Italic);
        CHECK(inner->paint.textColor.b == doctest::Approx(1.0f));
        CHECK(inner->paint.text.appliedCount == 1);
        CHECK(inner->paint.text.applied()[0].color.g == doctest::Approx(1.0f));
        const TextStyle style = textStyleOf(text->paint);
        REQUIRE(style.runs.size() == 3);
        CHECK(style.runs[2].parent == 1);
        REQUIRE(style.segments.size() == 4);
        CHECK(style.segments[1].run == 1);
        CHECK(style.segments[2].run == 2);
        CHECK(style.segments[3].run == 0);
    }

    TEST_CASE("text spans: malformed textRuns give no spans") {
        LayoutTree t(1);
        for (const char *runs: {"1,2,3", "a,b,c,d", "1,-1,0,1x", "1,-1,0,1,2"}) {
            PrimitiveNode *text = t.add(t.root, std::string(R"({"text":"abc","textRuns":")") + runs + "\"}",
                                        PrimitiveType::Text);
            CHECK(text->paint.text.spans.empty());
        }
    }

    TEST_CASE("text spans: forward and self parent indices become top level, negative offsets clamp") {
        LayoutTree t(1);
        PrimitiveNode *text = owner(t, R"({"text":"abcdef"})",
                                    runsOf({{9001, 1, 0, 1}, {9002, 1, 1, 2}, {9003, 0, -3, 2}, {9004, -1, -5, -2}}));

        const std::vector<TextSpan> &spans = text->paint.text.spans;
        REQUIRE(spans.size() == 4);
        CHECK(spans[0].parent == -1);
        CHECK(spans[1].parent == -1);
        CHECK(spans[2].parent == 0);
        CHECK(spans[2].start16 == 0);
        CHECK(spans[2].end16 == 2);
        CHECK(spans[3].start16 == 0);
        CHECK(spans[3].end16 == 0);
    }

    TEST_CASE("text spans: UTF-16 offsets inside a surrogate pair or past the end map to valid bytes") {
        LayoutTree t(1);
        PrimitiveNode *text = owner(t, "{\"text\":\"\\ud83d\\ude00ab\"}",
                                    runsOf({{9001, -1, 1, 3}, {9002, -1, 2, 99}}));

        const std::vector<TextSpan> &spans = text->paint.text.spans;
        REQUIRE(spans.size() == 2);
        REQUIRE(text->paint.textValue.size() == 6);
        CHECK(spans[0].byteStart == 0);
        CHECK(spans[0].byteEnd == 5);
        CHECK(spans[1].byteStart == 4);
        CHECK(spans[1].byteEnd == 6);
    }

    TEST_CASE("text spans: a span bound to the text node's own handle is ignored") {
        LayoutTree t(1);
        PrimitiveNode *text = t.add(t.root, R"({"text":"abc"})", PrimitiveType::Text);
        t.props(text, R"({"textRuns":")" + runsOf({{text->handle, -1, 0, 1}}) + "\"}");
        bind(t, text);

        REQUIRE(text->paint.text.spans.size() == 1);
        CHECK(text->paint.text.spans[0].node == nullptr);
        CHECK(text->paint.text.spanOwner == nullptr);
        CHECK(text->parent == t.root);
    }

    TEST_CASE("text spans: new textRuns keep the nodes of kept handles and detach dropped ones") {
        LayoutTree t(1);
        PrimitiveNode *kept = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *dropped = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"abcd"})",
                                    runsOf({{kept->handle, -1, 0, 2}, {dropped->handle, -1, 2, 4}}));
        REQUIRE(dropped->paint.text.spanOwner == text);

        t.props(text, R"({"textRuns":")" + runsOf({{kept->handle, -1, 1, 3}}) + "\"}");

        REQUIRE(text->paint.text.spans.size() == 1);
        CHECK(text->paint.text.spans[0].node == kept);
        CHECK(kept->paint.text.spanOwner == text);
        CHECK(dropped->paint.text.spanOwner == nullptr);
        CHECK(dropped->paint.text.spanIndex == -1);
        CHECK(dropped->parent == nullptr);
    }

    TEST_CASE("text spans: unbinding a span detaches it and lifts its nested spans to the text node") {
        LayoutTree t(1);
        PrimitiveNode *outer = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"abcd"})",
                                    runsOf({{outer->handle, -1, 0, 4}, {inner->handle, 0, 1, 2}}));
        REQUIRE(inner->parent == outer);

        unbindTextSpanNode(outer);

        CHECK(outer->parent == nullptr);
        CHECK(outer->paint.text.spanOwner == nullptr);
        CHECK(outer->paint.text.spanIndex == -1);
        REQUIRE_FALSE(text->paint.text.spans.empty());
        CHECK(text->paint.text.spans[0].node == nullptr);
        CHECK(inner->parent == text);
    }

    TEST_CASE("text spans: a nested span inherits from its parent span, not the text node") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *outer = t.add(nullptr, R"({"color":"#ff0000","fontWeight":300})", PrimitiveType::Text);
        PrimitiveNode *inner = t.add(nullptr, R"({"fontWeight":"bolder"})", PrimitiveType::Text);
        owner(t, R"({"text":"abcd","color":"#00ff00","fontWeight":700,"fontSize":10})",
              runsOf({{outer->handle, -1, 0, 4}, {inner->handle, 0, 1, 3}}));
        t.settle();

        CHECK(inner->paint.textColor.r == doctest::Approx(1.0f));
        CHECK(inner->paint.textColor.g == doctest::Approx(0.0f));
        CHECK(inner->paint.fontWeight == 400);
    }

    TEST_CASE("text spans: a span whose parent span is unbound inherits from the text node") {
        LayoutTree t(1);
        SpanFixture f(t.layout);
        PrimitiveNode *inner = t.add(nullptr, R"({})", PrimitiveType::Text);
        PrimitiveNode *text = owner(t, R"({"text":"abcd","color":"#00ff00","fontSize":10})",
                                    runsOf({{9001, -1, 0, 4}, {inner->handle, 0, 1, 3}}));
        t.settle();

        CHECK(inner->parent == text);
        CHECK(inner->paint.textColor.g == doctest::Approx(1.0f));
    }

    TEST_CASE("text spans: malformed textRuns warn and leave the text without spans") {
        std::vector<std::string> warnings;
        diag::resetWarnOnce();
        diag::setLogSink([&warnings](diag::LogLevel level, const char *msg) {
            if (level == diag::LogLevel::Warn) warnings.emplace_back(msg);
        });
        PrimitiveNode text;
        text.type = PrimitiveType::Text;
        applyTextRuns(&text, PropValue{std::string("1,-1,0,2")});
        REQUIRE(text.paint.text.spans.size() == 1);

        applyTextRuns(&text, PropValue{std::string("1,-1,x")});
        installBufferedLogSink();

        CHECK(text.paint.text.spans.empty());
        REQUIRE(warnings.size() == 1);
        CHECK(warnings[0].find("textRuns") != std::string::npos);
    }
}
