#include "paint_warning_fixture.h"

#include "layout/paint/paint_bits.h"
#include "render/primitive_node.h"
#include "render/text_params.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("paint text keys: keywords are trimmed and matched without case") {
        PaintWarningFixture f;
        CHECK(f.textOf(R"({"whiteSpace":" PRE-WRAP "})").whiteSpace == WhiteSpaceMode::PreWrap);
        CHECK(f.textOf(R"({"whiteSpace":"Pre"})").whiteSpace == WhiteSpaceMode::Pre);
        CHECK(f.with(R"({"textAlign":"-webkit-center"})")->paint.textAlign == creact::TextAlign::Center);
        CHECK(f.with(R"({"textAlign":"-WEBKIT-RIGHT"})")->paint.textAlign == creact::TextAlign::End);
        CHECK(f.with(R"({"textAlign":"justify"})")->paint.textAlign == creact::TextAlign::Justify);
        CHECK(f.textOf(R"({"wordBreak":"Break-All"})").wordBreak == WordBreakMode::BreakAll);
        CHECK(f.textOf(R"({"overflowWrap":"anywhere"})").overflowWrap == OverflowWrapMode::Anywhere);
        CHECK(f.textOf(R"({"hyphens":"AUTO"})").hyphens == HyphensMode::Auto);
        CHECK(f.textOf(R"({"textAlignLast":"right"})").alignLast == TextAlignLastMode::End);
        CHECK(f.textOf(R"({"textTransform":"Capitalize"})").transform == TextTransformMode::Capitalize);
        CHECK(f.textOf(R"({"fontStyle":"ITALIC"})").fontStyle == creact::FontSlant::Italic);
        CHECK(f.textOf(R"({"fontStyle":"oblique 12deg"})").fontStyle == creact::FontSlant::Oblique);
        CHECK(f.log.all().empty());
    }

    TEST_CASE("paint text keys: an unknown keyword warns with the key and leaves the default, not explicit") {
        PaintWarningFixture f;
        const PrimitiveNode *white = f.with(R"({"whiteSpace":"pre-warp"})");
        CHECK(white->paint.text.whiteSpace == WhiteSpaceMode::Normal);
        CHECK_FALSE(has(white->paint.explicitMask, PaintBits::WhiteSpace));
        const PrimitiveNode *align = f.with(R"({"textAlign":"middle"})");
        CHECK(align->paint.textAlign == creact::TextAlign::Start);
        CHECK_FALSE(has(align->paint.explicitMask, PaintBits::TextAlign));
        const TextParams &breaks = f.textOf(R"({"wordBreak":"brake-all"})");
        CHECK(breaks.wordBreak == WordBreakMode::Normal);
        CHECK_FALSE(has(breaks.explicitMask, TextBits::WordBreak));
        CHECK(f.textOf(R"({"hyphens":"yes"})").hyphens == HyphensMode::Manual);
        CHECK(f.textOf(R"({"textAlignLast":"middle"})").alignLast == TextAlignLastMode::Auto);
        CHECK(f.textOf(R"({"textDecorationStyle":"wavey"})").decoration.style == DecorationStyle::Solid);
        CHECK(f.textOf(R"({"verticalAlign":"center"})").verticalAlign.kind == VerticalAlignKind::Baseline);
        CHECK(f.textOf(R"({"fontStyle":"itallic"})").fontStyle == creact::FontSlant::Normal);

        for (const char *key:
             {"whiteSpace", "textAlign", "wordBreak", "hyphens", "textAlignLast", "textDecorationStyle",
              "verticalAlign", "fontStyle"}) {
            CAPTURE(key);
            CHECK(f.log.contains(key));
        }
    }

    TEST_CASE("paint text keys: text-transform matches whole keywords only") {
        PaintWarningFixture f;
        const PrimitiveNode *upper = f.with(R"({"textTransform":"UPPERCASE"})");
        CHECK(upper->paint.text.transform == TextTransformMode::Uppercase);
        CHECK(upper->paint.text.isUppercase());
        const PrimitiveNode *fake = f.with(R"({"textTransform":"not-uppercase"})");
        CHECK(fake->paint.text.transform == TextTransformMode::None);
        CHECK_FALSE(fake->paint.text.isUppercase());
        CHECK(f.textOf(R"({"textTransform":"full-width"})").transform == TextTransformMode::None);
        CHECK(f.log.contains("textTransform"));
    }

    TEST_CASE("paint text keys: em lengths are a percentage for decorations and rejected elsewhere") {
        PaintWarningFixture f;
        const TextParams &offset = f.textOf(R"({"textUnderlineOffset":"0.2em"})");
        CHECK(offset.underlineOffset.kind == DecorationLength::Kind::Percent);
        CHECK(offset.underlineOffset.value == doctest::Approx(20.0f));
        const TextParams &thick = f.textOf(R"({"textDecorationThickness":"0.1em"})");
        CHECK(thick.decoration.thickness.kind == DecorationLength::Kind::Percent);
        CHECK(thick.decoration.thickness.value == doctest::Approx(10.0f));
        CHECK(f.textOf(R"({"textDecorationThickness":"3px"})").decoration.thickness.kind == DecorationLength::Kind::Px);
        CHECK(f.textOf(R"({"textUnderlineOffset":"from-font"})").underlineOffset.kind ==
              DecorationLength::Kind::FromFont);
        CHECK(f.log.all().empty());

        CHECK(f.textOf(R"({"wordSpacing":"0.25em"})").wordSpacing == doctest::Approx(0.0f));
        CHECK(f.log.contains("wordSpacing"));
        CHECK(f.textOf(R"({"textIndent":"2em"})").textIndent == doctest::Approx(0.0f));
        CHECK(f.log.contains("textIndent"));
        CHECK(f.textOf(R"({"wordSpacing":"3px"})").wordSpacing == doctest::Approx(3.0f));
        CHECK(f.textOf(R"({"wordSpacing":"normal"})").wordSpacing == doctest::Approx(0.0f));
        const TextParams &indent = f.textOf(R"({"textIndent":"10%"})");
        CHECK(indent.textIndent == doctest::Approx(10.0f));
        CHECK(indent.textIndentPercent);
    }

    TEST_CASE("paint text keys: tabSize reads numbers and px lengths and warns on other units") {
        PaintWarningFixture f;
        CHECK(f.textOf(R"({"tabSize":"4"})").tabSize == doctest::Approx(4.0f));
        const TextParams &px = f.textOf(R"({"tabSize":"12px"})");
        CHECK(px.tabSize == doctest::Approx(12.0f));
        CHECK(px.tabSizePx);
        CHECK(f.textOf(R"({"tabSize":-3})").tabSize == doctest::Approx(0.0f));
        CHECK(f.textOf(R"({"tabSize":"2em"})").tabSize == doctest::Approx(8.0f));
        CHECK(f.log.contains("tabSize"));
    }

    TEST_CASE("paint text keys: lineClamp reads whole positive counts and warns on words") {
        PaintWarningFixture f;
        CHECK(f.textOf(R"({"lineClamp":"3"})").lineClamp == 3);
        CHECK(f.textOf(R"({"lineClamp":2.9})").lineClamp == 2);
        CHECK(f.textOf(R"({"lineClamp":-1})").lineClamp == 0);
        CHECK(f.textOf(R"({"lineClamp":"none"})").lineClamp == 0);
        CHECK_FALSE(f.log.contains("lineClamp"));
        CHECK(f.textOf(R"({"lineClamp":"three"})").lineClamp == 0);
        CHECK(f.log.contains("lineClamp"));
    }

    TEST_CASE("paint text keys: verticalAlign reads lengths, percentages and keywords") {
        PaintWarningFixture f;
        const VerticalAlignSpec &length = f.textOf(R"({"verticalAlign":"4px"})").verticalAlign;
        CHECK(length.kind == VerticalAlignKind::Length);
        CHECK(length.value == doctest::Approx(4.0f));
        const VerticalAlignSpec &percent = f.textOf(R"({"verticalAlign":"-25%"})").verticalAlign;
        CHECK(percent.kind == VerticalAlignKind::Percent);
        CHECK(percent.value == doctest::Approx(-25.0f));
        CHECK(f.textOf(R"({"verticalAlign":"super"})").verticalAlign.kind == VerticalAlignKind::Super);
        CHECK(f.log.all().empty());
    }
}
