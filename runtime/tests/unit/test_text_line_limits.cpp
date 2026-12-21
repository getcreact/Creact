#include <doctest/doctest.h>

#include "line_break_fixture.h"

#include "layout/text_line_breaking.h"

namespace creact::test {
    TEST_CASE("text line limits: text-indent applies to the first line only") {
        LineBreaker t("aa bb");
        t.style.textIndent = 20.0f;
        CHECK(t.texts(45.0f) == Texts{"aa", "bb"});
        CHECK(t.result.lines[0].indent == doctest::Approx(20));
        CHECK(t.result.lines[1].indent == doctest::Approx(0));

        t.breakAt(-1.0f);
        CHECK(t.result.longestLine == doctest::Approx(70));

        LineBreaker percent("aa");
        percent.style.textIndent = 50.0f;
        percent.style.textIndentPercent = true;
        CHECK(percent.breakAt(100.0f).lines[0].indent == doctest::Approx(50));
        CHECK(percent.breakAt(-1.0f).lines[0].indent == doctest::Approx(0));

        LineBreaker plain("aa");
        plain.style.textIndent = 20.0f;
        plain.style.plain = true;
        CHECK(plain.breakAt(-1.0f).lines[0].indent == doctest::Approx(0));
    }

    TEST_CASE("text line limits: line-clamp only truncates when text follows") {
        LineBreaker spaces("aa bb\n   ");
        spaces.style.lineClamp = 2;
        spaces.breakAt(25.0f);
        REQUIRE(spaces.result.lines.size() >= 2);
        CHECK_FALSE(spaces.result.clamped);
        CHECK_FALSE(spaces.result.lines[1].ellipsis);

        LineBreaker more("aa bb cc");
        more.style.lineClamp = 2;
        const TextLayoutResult &r = more.breakAt(25.0f);
        REQUIRE(r.lines.size() == 2);
        CHECK(r.clamped);
        CHECK(r.lines[1].ellipsis);
        CHECK(r.lines[1].contentEnd == 4);
        CHECK(r.lines[1].width == doctest::Approx(16));
    }

    TEST_CASE("text line limits: line-clamp without a width adds the ellipsis") {
        LineBreaker t("aa\nbb");
        t.style.lineClamp = 1;
        const TextLayoutResult &r = t.breakAt(-1.0f);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.clamped);
        CHECK(r.lines[0].ellipsis);
        CHECK(r.lines[0].width == doctest::Approx(26));
    }

    TEST_CASE("text line limits: text-overflow ellipsis cuts back to fit") {
        LineBreaker nothing("aaaa");
        nothing.style.whiteSpace = WhiteSpaceMode::NoWrap;
        nothing.style.ellipsis = true;
        const TextLayoutResult &r = nothing.breakAt(5.0f);
        REQUIRE(r.lines.size() == 1);
        CHECK(r.lines[0].contentEnd == r.lines[0].first);
        CHECK(r.lines[0].width == doctest::Approx(6));
        CHECK(r.longestLine == doctest::Approx(40));

        LineBreaker spaces("aa bbbb");
        spaces.style.whiteSpace = WhiteSpaceMode::NoWrap;
        spaces.style.ellipsis = true;
        CHECK(spaces.texts(40.0f) == Texts{"aa"});
        CHECK(spaces.result.lines[0].width == doctest::Approx(26));
    }

    TEST_CASE("text line limits: justification counts skip hidden and hanging chars") {
        LineBreaker words("a b  c");
        CHECK(words.breakAt(-1.0f).lines[0].separators == 3);

        LineBreaker hanging("a b ");
        CHECK(hanging.breakAt(-1.0f).lines[0].separators == 1);

        LineBreaker cjk("###");
        CHECK(cjk.breakAt(-1.0f).lines[0].cjkGaps == 2);

        LineBreaker hidden("#^#");
        CHECK(hidden.breakAt(-1.0f).lines[0].cjkGaps == 1);

        LineBreaker latin("abc");
        CHECK(latin.breakAt(-1.0f).lines[0].cjkGaps == 0);
    }
}
