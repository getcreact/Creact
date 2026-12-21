#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "text_layout_fixture.h"

#include "layout/text_collapse.h"
#include "layout/text_layout.h"
#include "render/text_style.h"

#include <cmath>
#include <string>

namespace creact::test {
    namespace {
        const std::string kZeroWidthJoiner = "\xE2\x80\x8D";
        const std::string kCombiningAcute = "\xCC\x81";
    }

    TEST_CASE("text layout: text-transform maps case beyond ascii, expands sharp s and capitalizes only word-starting letters") {
        CHECK(transformText("straße éa", TextTransformMode::Uppercase) == "STRASSE ÉA");
        CHECK(transformText("ÀBC ΣΑ Жк", TextTransformMode::Lowercase) == "àbc σα жк");
        CHECK(transformText("hello wide-world (yes) 3d", TextTransformMode::Capitalize) == "Hello Wide-world (Yes) 3d");
    }

    TEST_CASE("text layout: tab-size sets tab stops in spaces or pixels") {
        TextLayoutProbe l;
        l.style.whiteSpace = WhiteSpaceMode::Pre;
        l.style.tabSize = 4;
        CHECK(l.run("a\tb", -1.0f).lines[0].width == doctest::Approx(30.0f));
        l.style.tabSize = 50;
        l.style.tabSizePx = true;
        CHECK(l.run("a\tb", -1.0f).lines[0].width == doctest::Approx(60.0f));
        l.style.whiteSpace = WhiteSpaceMode::Normal;
        CHECK(l.run("a\tb", -1.0f).lines[0].width == doctest::Approx(25.0f));
    }

    TEST_CASE("text layout: letter-spacing and word-spacing add to advances") {
        TextLayoutProbe l;
        l.style.letterSpacing = 1.0f;
        l.style.wordSpacing = 3.0f;
        CHECK(l.run("a b", -1.0f).lines[0].width == doctest::Approx(31.0f));
    }

    TEST_CASE("text layout: line-clamp keeps N lines and ends the last with an ellipsis that fits") {
        TextLayoutProbe l;
        l.style.lineClamp = 2;
        const TextLayoutResult &r = l.run("aaa bbb ccc ddd", 35.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.clamped);
        CHECK(r.lines[1].ellipsis);
        CHECK(r.lines[1].width <= 35.0f + kTextFitTolerance);
        CHECK(l.lines("aaa bbb ccc ddd", 35.0f) == Lines{"aaa", "bb"});
        const TextLayoutResult &fits = l.run("aaa bbb", 35.0f);
        CHECK(fits.lines.size() == 2);
        CHECK_FALSE(fits.lines[1].ellipsis);
    }

    TEST_CASE("text layout: text-overflow ellipsis truncates an overflowing single line") {
        TextLayoutProbe l;
        l.style.whiteSpace = WhiteSpaceMode::NoWrap;
        l.style.ellipsis = true;
        const TextLayoutResult &r = l.run("abcdefgh", 50.0f);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.lines[0].ellipsis);
        CHECK(l.lines("abcdefgh", 50.0f) == Lines{"abcd"});
        CHECK(r.lines[0].width == doctest::Approx(46.0f));
        CHECK(r.longestLine == doctest::Approx(80.0f));
        CHECK_FALSE(l.run("abc", 50.0f).lines[0].ellipsis);
    }

    TEST_CASE("text layout: text-indent narrows the first line only") {
        TextLayoutProbe l;
        l.style.textIndent = 20.0f;
        const TextLayoutResult &r = l.run("aaa bbb ccc", 70.0f);
        CHECK(r.lines[0].indent == doctest::Approx(20.0f));
        CHECK(l.lines("aaa bbb ccc", 70.0f) == Lines{"aaa", "bbb ccc"});
    }

    TEST_CASE("text layout: default ignorables and joiners take no width and never split clusters") {
        TextLayoutProbe l;
        CHECK(l.run("a" + kZeroWidthJoiner + "b", -1.0f).lines[0].width == doctest::Approx(20.0f));
        CHECK(l.run("e" + kCombiningAcute, -1.0f).lines[0].width == doctest::Approx(20.0f));
        l.style.overflowWrap = OverflowWrapMode::Anywhere;
        const Lines lines = l.lines("ae" + kCombiningAcute + "e" + kCombiningAcute, 25.0f);
        for (const std::string &s: lines) CHECK(s.rfind(kCombiningAcute, 0) != 0);
    }

    TEST_CASE("text layout: collapsed text sets the width, line-clamp caps the height, baseline rows align first baselines") {
        MonoGlyphs glyphs;
        LayoutTree t;
        t.layout.setMeasureGlyphSource(&glyphs);
        auto *row = t.add(t.root, R"({"display":"flex","flexDirection":"row","alignItems":"baseline"})");
        auto *big = t.add(row, R"({"text":"Big","fontSize":40})", PrimitiveType::Text);
        auto *small = t.add(row, R"({"text":"  small   text  ","fontSize":10})", PrimitiveType::Text);
        auto *clamped = t.add(t.root, R"({"text":"aaa bbb ccc ddd eee","lineClamp":2,"fontSize":10,"width":40})",
                              PrimitiveType::Text);
        t.settle(400.0f, 300.0f);

        CHECK(small->layout.w == doctest::Approx(95.0f));
        CHECK(clamped->layout.h == doctest::Approx(25.0f));
        const float bigBaseline = big->layout.y + 0.125f * 40.0f + 32.0f;
        const float smallBaseline = small->layout.y + 0.125f * 10.0f + 8.0f;
        CHECK(std::fabs(bigBaseline - smallBaseline) <= 1.0f);
        CHECK(small->layout.y > 20.0f);
    }
}
