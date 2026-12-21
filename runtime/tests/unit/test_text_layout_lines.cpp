#include <doctest/doctest.h>

#include "line_break_fixture.h"

#include "layout/text_line_breaking.h"

namespace creact::test {
    TEST_CASE("text lines: unconstrained width makes one line") {
        LineBreaker t("hello world");
        const TextLayoutResult &r = t.breakAt(-1.0f);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.lines[0].width == doctest::Approx(110));
        CHECK(r.lines[0].forced);
        CHECK(r.longestLine == doctest::Approx(110));
    }

    TEST_CASE("text lines: empty text makes one empty line") {
        LineBreaker t("");
        const TextLayoutResult &r = t.breakAt(50.0f);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.lines[0].contentEnd == 0);
        CHECK(r.lines[0].width == doctest::Approx(0));
    }

    TEST_CASE("text lines: fit tolerance is half a pixel") {
        LineBreaker t("aaa bbb");
        CHECK(t.texts(70.0f) == Texts{"aaa bbb"});
        CHECK(t.texts(69.6f) == Texts{"aaa bbb"});
        CHECK(t.texts(69.4f) == Texts{"aaa", "bbb"});
    }

    TEST_CASE("text lines: trailing spaces hang unless break-spaces") {
        LineBreaker t("aaa   bbb");
        const TextLayoutResult &r = t.breakAt(35.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.lines[0].contentEnd == 3);
        CHECK(r.lines[0].last == 6);
        CHECK(r.lines[0].width == doctest::Approx(30));
        CHECK_FALSE(r.lines[0].forced);

        LineBreaker spaces("aa  bb");
        spaces.style.whiteSpace = WhiteSpaceMode::BreakSpaces;
        CHECK(spaces.texts(30.0f) == Texts{"aa ", " bb"});
    }

    TEST_CASE("text lines: nowrap and pre never wrap") {
        LineBreaker t("aaa bbb");
        t.style.whiteSpace = WhiteSpaceMode::NoWrap;
        CHECK(t.texts(20.0f) == Texts{"aaa bbb"});
        t.style.whiteSpace = WhiteSpaceMode::Pre;
        CHECK(t.texts(20.0f) == Texts{"aaa bbb"});
    }

    TEST_CASE("text lines: a long word overflows to the next opportunity") {
        LineBreaker t("aaaaa bb");
        CHECK(t.texts(30.0f) == Texts{"aaaaa", "bb"});
        CHECK(t.result.lines[0].width == doctest::Approx(50));
    }

    TEST_CASE("text lines: overflow-wrap anywhere cuts before the overflowing char") {
        LineBreaker t("aaaaa bb");
        t.style.overflowWrap = OverflowWrapMode::Anywhere;
        CHECK(t.texts(30.0f) == Texts{"aaa", "aa", "bb"});

        LineBreaker cluster("aa+a");
        cluster.style.overflowWrap = OverflowWrapMode::Anywhere;
        CHECK(cluster.texts(25.0f) == Texts{"aa+", "a"});

        LineBreaker wordBreak("aaaa");
        wordBreak.style.wordBreak = WordBreakMode::BreakWord;
        CHECK(wordBreak.texts(20.0f) == Texts{"aa", "aa"});
    }

    TEST_CASE("text lines: newlines force lines and keep empty ones") {
        LineBreaker t("ab\ncd");
        CHECK(t.texts(-1.0f) == Texts{"ab", "cd"});
        CHECK(t.result.lines[0].forced);
        CHECK(t.result.lines[0].last == 3);

        LineBreaker empty("a\n\nb");
        CHECK(empty.texts(-1.0f) == Texts{"a", "", "b"});
    }

    TEST_CASE("text lines: a soft hyphen break shows the hyphen") {
        LineBreaker t("aaa^bbb");
        const TextLayoutResult &r = t.breakAt(45.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.lines[0].hyphen);
        CHECK(r.lines[0].width == doctest::Approx(34));
        CHECK_FALSE(r.lines[1].hyphen);
    }

    TEST_CASE("text lines: a soft hyphen that does not fit loses to an earlier opportunity") {
        LineBreaker t("x aaa^bbb");
        const Texts lines = t.texts(52.0f);
        REQUIRE(lines.size() >= 2);
        CHECK(lines.front() == "x");
        CHECK_FALSE(t.result.lines[0].hyphen);
        for (const TextLine &l: t.result.lines) CHECK(l.width <= 52.5f);
    }

    TEST_CASE("text lines: a soft hyphen that does not fit is still the first opportunity") {
        LineBreaker t("aaa^bbb");
        const TextLayoutResult &r = t.breakAt(32.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.lines[0].hyphen);
        CHECK(r.lines[0].width == doctest::Approx(34));
    }

    TEST_CASE("text lines: tabs advance to the next stop") {
        LineBreaker start("\ta");
        CHECK(start.breakAt(-1.0f).chars[0].advance == doctest::Approx(40));

        LineBreaker mid("a\tb");
        const TextLayoutResult &r = mid.breakAt(-1.0f);
        CHECK(r.chars[1].advance == doctest::Approx(30));
        CHECK(r.chars[2].x == doctest::Approx(40));

        LineBreaker close("aaaa\t");
        CHECK(close.breakAt(-1.0f, 41.0f).chars[4].advance == doctest::Approx(42));

        LineBreaker none("a\tb");
        CHECK(none.breakAt(-1.0f, 0.0f).chars[1].advance == doctest::Approx(0));

        LineBreaker indented("\ta");
        indented.style.textIndent = 5.0f;
        CHECK(indented.breakAt(-1.0f).chars[0].advance == doctest::Approx(35));
    }
}
