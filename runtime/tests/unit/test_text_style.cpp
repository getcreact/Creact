#include <doctest/doctest.h>

#include "layout/text_style_of.h"
#include "render/primitive_node.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        struct Segment {
            uint32_t end;
            uint16_t run;

            bool operator==(const Segment &) const = default;
        };

        std::vector<Segment> segmentsOf(const TextStyle &s) {
            std::vector<Segment> out;
            for (const TextRunSegment &seg: s.segments) out.push_back(Segment{seg.end, seg.run});

            return out;
        }

        TextSpan spanOf(uint32_t start, uint32_t end, int32_t parent = -1) {
            TextSpan span;
            span.byteStart = start;
            span.byteEnd = end;
            span.parent = parent;

            return span;
        }
    }

    TEST_CASE("text style: spans become runs and nested segments") {
        PrimitiveNode::Paint p;
        p.textValue = "abcdef";
        p.letterSpacing = 2.0f;
        p.text.spans = {spanOf(1, 5), spanOf(2, 3, 0)};
        const TextStyle s = textStyleOf(p);
        REQUIRE(s.runs.size() == 3);
        CHECK(s.runs[1].letterSpacing == doctest::Approx(2));
        CHECK(s.runs[2].parent == 1);
        CHECK(segmentsOf(s) == std::vector<Segment>{{1, 0}, {2, 1}, {3, 2}, {5, 1}, {6, 0}});
    }

    TEST_CASE("text style: adjacent spans get separate segments, offsets past the text clamp and nested spans stack runs") {
        PrimitiveNode::Paint p;
        p.textValue = "abcdef";
        p.text.spans = {spanOf(0, 2), spanOf(2, 4)};
        CHECK(segmentsOf(textStyleOf(p)) == std::vector<Segment>{{2, 1}, {4, 2}, {6, 0}});

        p.text.spans = {spanOf(4, 100)};
        CHECK(segmentsOf(textStyleOf(p)) == std::vector<Segment>{{4, 0}, {6, 1}});

        p.text.spans = {spanOf(0, 6), spanOf(1, 5, 0), spanOf(2, 3, 1)};
        CHECK(segmentsOf(textStyleOf(p)) == std::vector<Segment>{{1, 1}, {2, 2}, {3, 3}, {5, 2}, {6, 1}});
    }

    TEST_CASE("text style: a span with a node uses that node's paint") {
        PrimitiveNode child;
        child.paint.fontSize = 30.0f;
        child.paint.text.verticalAlign = VerticalAlignSpec{VerticalAlignKind::Super};
        PrimitiveNode::Paint p;
        p.textValue = "abc";
        p.text.spans = {spanOf(0, 1)};
        p.text.spans[0].node = &child;
        const TextStyle s = textStyleOf(p);
        REQUIRE(s.runs.size() == 2);
        CHECK(s.runs[1].size == doctest::Approx(30));
        CHECK(s.runs[1].verticalAlign.kind == VerticalAlignKind::Super);
        CHECK(s.runs[0].verticalAlign.kind == VerticalAlignKind::Baseline);
    }

    TEST_CASE("text style: white-space and text-transform come from the text params") {
        PrimitiveNode::Paint p;
        p.text.whiteSpace = WhiteSpaceMode::Pre;
        p.text.transform = TextTransformMode::Lowercase;
        const TextStyle explicitStyle = textStyleOf(p);
        CHECK(explicitStyle.whiteSpace == WhiteSpaceMode::Pre);
        CHECK(explicitStyle.transform == TextTransformMode::Lowercase);
    }
}
