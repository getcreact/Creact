#include <doctest/doctest.h>

#include "render/backend/draw/text_lines.h"
#include "render/primitive_node.h"

#include <cstdint>

namespace creact::test {
    namespace {
        using Paint = PrimitiveNode::Paint;

        TextLine lineOf(float width, uint32_t separators = 0, uint32_t cjkGaps = 0) {
            TextLine line;
            line.width = width;
            line.separators = separators;
            line.cjkGaps = cjkGaps;

            return line;
        }
    }

    TEST_CASE("line placement: unknown width keeps the line at its indent") {
        TextLine line = lineOf(60.0f, 2);
        line.indent = 7.0f;
        const LinePlacement p = placeLine(line, TextAlign::Justify, TextAlignLastMode::Auto, -1.0f);
        CHECK(p.x == doctest::Approx(7.0f));
        CHECK(p.separatorExtra == doctest::Approx(0.0f));
        CHECK(p.charExtra == doctest::Approx(0.0f));
    }

    TEST_CASE("line placement: the indent takes free space before center and end") {
        TextLine line = lineOf(60.0f);
        line.indent = 20.0f;
        CHECK(placeLine(line, TextAlign::Center, TextAlignLastMode::Auto, 100.0f).x == doctest::Approx(30.0f));
        CHECK(placeLine(line, TextAlign::End, TextAlignLastMode::Auto, 100.0f).x == doctest::Approx(40.0f));

        line.separators = 2;
        CHECK(placeLine(line, TextAlign::Justify, TextAlignLastMode::Auto, 100.0f).separatorExtra ==
              doctest::Approx(10.0f));
    }

    TEST_CASE("line placement: an overflowing line starts at its indent and is not justified") {
        TextLine line = lineOf(120.0f, 3);
        line.indent = 5.0f;
        CHECK(placeLine(line, TextAlign::Center, TextAlignLastMode::Auto, 100.0f).x == doctest::Approx(5.0f));
        CHECK(placeLine(line, TextAlign::End, TextAlignLastMode::Auto, 100.0f).x == doctest::Approx(5.0f));
        CHECK(placeLine(line, TextAlign::Justify, TextAlignLastMode::Auto, 100.0f).separatorExtra ==
              doctest::Approx(0.0f));
    }

    TEST_CASE("line placement: an ellipsis line never justifies but keeps other alignments") {
        TextLine line = lineOf(60.0f, 2);
        line.ellipsis = true;
        const LinePlacement justified = placeLine(line, TextAlign::Start, TextAlignLastMode::Justify, 100.0f);
        CHECK(justified.x == doctest::Approx(0.0f));
        CHECK(justified.separatorExtra == doctest::Approx(0.0f));
        CHECK(placeLine(line, TextAlign::Center, TextAlignLastMode::Auto, 100.0f).x == doctest::Approx(20.0f));
    }

    TEST_CASE("line placement: text-align-last start and end override the alignment of a forced line") {
        TextLine line = lineOf(60.0f);
        line.forced = true;
        CHECK(placeLine(line, TextAlign::Center, TextAlignLastMode::Start, 100.0f).x == doctest::Approx(0.0f));
        CHECK(placeLine(line, TextAlign::Center, TextAlignLastMode::End, 100.0f).x == doctest::Approx(40.0f));
    }

    TEST_CASE("line placement: justify uses word separators first, then CJK gaps") {
        const LinePlacement none = placeLine(lineOf(60.0f), TextAlign::Justify, TextAlignLastMode::Auto, 100.0f);
        CHECK(none.separatorExtra == doctest::Approx(0.0f));
        CHECK(none.charExtra == doctest::Approx(0.0f));

        const LinePlacement both = placeLine(lineOf(60.0f, 4, 8), TextAlign::Justify, TextAlignLastMode::Auto, 100.0f);
        CHECK(both.separatorExtra == doctest::Approx(10.0f));
        CHECK(both.charExtra == doctest::Approx(0.0f));
    }

    TEST_CASE("line placement: justify spreads free space over separators, a forced line only with text-align-last") {
        TextLine line = lineOf(60.0f, 2);
        const LinePlacement justified = placeLine(line, TextAlign::Justify, TextAlignLastMode::Auto, 100.0f);
        CHECK(justified.separatorExtra == doctest::Approx(20.0f));
        CHECK(justified.x == doctest::Approx(0.0f));

        line.forced = true;
        CHECK(placeLine(line, TextAlign::Justify, TextAlignLastMode::Auto, 100.0f).separatorExtra ==
              doctest::Approx(0.0f));
        CHECK(placeLine(line, TextAlign::Justify, TextAlignLastMode::Center, 100.0f).x == doctest::Approx(20.0f));
        const LinePlacement lastJustified = placeLine(line, TextAlign::Start, TextAlignLastMode::Justify, 100.0f);
        CHECK(lastJustified.separatorExtra == doctest::Approx(20.0f));
    }

    TEST_CASE("line placement: a justified line without separators spreads its free space over CJK gaps") {
        const LinePlacement p = placeLine(lineOf(40.0f, 0, 3), TextAlign::Justify, TextAlignLastMode::Auto, 100.0f);
        CHECK(p.charExtra == doctest::Approx(20.0f));
    }
}
