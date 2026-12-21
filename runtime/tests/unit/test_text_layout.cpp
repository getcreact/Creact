#include <doctest/doctest.h>

#include "text_layout_fixture.h"

#include "layout/text_collapse.h"
#include "layout/text_layout.h"
#include "render/text_style.h"

#include <string>

namespace creact::test {
    namespace {
        const std::string kSoftHyphen = "\xC2\xAD";
    }

    TEST_CASE("text layout: white-space normal, nowrap and pre-line collapse spaces, pre modes keep them and fold CRLF") {
        const std::string src = "  a \t b\n\n  c  ";
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::Normal) == "a b c");
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::NoWrap) == "a b c");
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::PreLine) == "a b\n\nc");
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::Pre) == src);
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::PreWrap) == src);
        CHECK(collapseWhiteSpace(src, WhiteSpaceMode::BreakSpaces) == src);
        CHECK(collapseWhiteSpace("a\r\nb", WhiteSpaceMode::Pre) == "a\nb");
        CHECK(collapseWhiteSpace("a  b", WhiteSpaceMode::Normal) == "a  b");
    }

    TEST_CASE("text layout: normal white-space wraps at spaces and trims trailing space") {
        TextLayoutProbe l;
        CHECK(l.lines("aaa bbb ccc", 70.0f) == Lines{"aaa bbb", "ccc"});
        const TextLayoutResult &r = l.run("aaa bbb ccc", 70.0f);
        CHECK(r.lines[0].width == doctest::Approx(65.0f));
        CHECK(r.longestLine == doctest::Approx(65.0f));
        CHECK(l.lines("aaa   bbb", -1.0f) == Lines{"aaa bbb"});
    }

    TEST_CASE("text layout: nowrap and pre never soft-wrap; pre keeps newlines") {
        TextLayoutProbe l;
        l.style.whiteSpace = WhiteSpaceMode::NoWrap;
        CHECK(l.lines("aaa bbb ccc", 20.0f) == Lines{"aaa bbb ccc"});
        l.style.whiteSpace = WhiteSpaceMode::Pre;
        CHECK(l.lines("aa  b\ncc\n", 10.0f) == Lines{"aa  b", "cc"});
        CHECK(l.lines("a\n\nb", 100.0f) == Lines{"a", "", "b"});
    }

    TEST_CASE("text layout: pre-wrap hangs trailing spaces, break-spaces wraps them") {
        TextLayoutProbe l;
        l.style.whiteSpace = WhiteSpaceMode::PreWrap;
        CHECK(l.lines("aa      bb", 30.0f) == Lines{"aa", "bb"});
        l.style.whiteSpace = WhiteSpaceMode::BreakSpaces;
        const Lines broken = l.lines("aa      bb", 30.0f);
        REQUIRE(broken.size() >= 2);
        CHECK(broken.back() == "bb");
    }

    TEST_CASE("text layout: pre-line collapses spaces but keeps newlines") {
        TextLayoutProbe l;
        l.style.whiteSpace = WhiteSpaceMode::PreLine;
        CHECK(l.lines("a   b \n  c", 200.0f) == Lines{"a b", "c"});
    }

    TEST_CASE("text layout: overflow-wrap normal overflows; anywhere and break-word split long words") {
        TextLayoutProbe l;
        CHECK(l.lines("abcdefgh ij", 35.0f) == Lines{"abcdefgh", "ij"});
        l.style.overflowWrap = OverflowWrapMode::Anywhere;
        CHECK(l.lines("abcdefgh ij", 35.0f) == Lines{"abc", "def", "gh", "ij"});
        l.style.overflowWrap = OverflowWrapMode::BreakWord;
        CHECK(l.lines("ab abcdefgh", 35.0f) == Lines{"ab", "abc", "def", "gh"});
        l.style.overflowWrap = OverflowWrapMode::Normal;
        l.style.wordBreak = WordBreakMode::BreakWord;
        CHECK(l.lines("abcdefgh", 35.0f) == Lines{"abc", "def", "gh"});
    }

    TEST_CASE("text layout: word-break break-all breaks between letters without carrying the word") {
        TextLayoutProbe l;
        l.style.wordBreak = WordBreakMode::BreakAll;
        CHECK(l.lines("ab cdefg", 45.0f) == Lines{"ab cd", "efg"});
    }

    TEST_CASE("text layout: CJK breaks between ideographs unless keep-all") {
        TextLayoutProbe l;
        const std::string han = "一二三四五";
        CHECK(l.lines(han, 25.0f).size() == 3);
        l.style.wordBreak = WordBreakMode::KeepAll;
        CHECK(l.lines(han, 25.0f).size() == 1);
    }

    TEST_CASE("text layout: no break before closing punctuation") {
        TextLayoutProbe l;
        const Lines lines = l.lines("一一。", 15.0f);
        CHECK(lines.back() == "一。");
    }

    TEST_CASE("text layout: hyphens break after hyphens and at soft hyphens with a visible hyphen") {
        TextLayoutProbe l;
        CHECK(l.lines("well-known", 55.0f) == Lines{"well-", "known"});
        const TextLayoutResult &r = l.run("hyph" + kSoftHyphen + "enation", 55.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.lines[0].hyphen);
        CHECK(r.lines[0].width == doctest::Approx(44.0f));
        CHECK(r.lines[1].width == doctest::Approx(70.0f));
        CHECK(l.run("ab" + kSoftHyphen + "cd", -1.0f).lines[0].width == doctest::Approx(40.0f));
        l.style.hyphens = HyphensMode::None;
        CHECK(l.run("hyph" + kSoftHyphen + "enation", 55.0f).lines.size() == 1);
    }
}
