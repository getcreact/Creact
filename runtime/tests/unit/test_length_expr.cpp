#include "layout/yoga/length_expr.h"
#include "layout/yoga/length_parse.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <string_view>

namespace creact::test {
    namespace {
        float evalCss(std::string_view css, LengthContext c = {}) {
            const std::optional<LengthExpr> e = parseLengthExpr(css);
            REQUIRE_MESSAGE(e.has_value(), std::string(css));

            return e->eval(c);
        }

        bool parses(std::string_view css) {
            return parseLengthExpr(css).has_value();
        }
    }

    TEST_CASE("length expr: plain numbers and context-free units convert to px in any case") {
        CHECK(evalCss("12") == doctest::Approx(12));
        CHECK(evalCss("  12px  ") == doctest::Approx(12));
        CHECK(evalCss("-4.5px") == doctest::Approx(-4.5));
        CHECK(evalCss("+5px") == doctest::Approx(5));
        CHECK(evalCss(".5px") == doctest::Approx(0.5));
        CHECK(evalCss("1in") == doctest::Approx(96));
        CHECK(evalCss("72pt") == doctest::Approx(96));
        CHECK(evalCss("2.54cm") == doctest::Approx(96));
        CHECK(evalCss("4Q") == doctest::Approx(96.0f / 25.4f));
        CHECK(evalCss("2rem") == doctest::Approx(32));
        CHECK(evalCss("2PX") == doctest::Approx(2));
    }

    TEST_CASE("length expr: percent and viewport units use the context") {
        const LengthContext c{.percentBase = 200, .viewportW = 800, .viewportH = 600};
        CHECK(evalCss("50%", c) == doctest::Approx(100));
        CHECK(evalCss("50vw", c) == doctest::Approx(400));
        CHECK(evalCss("10vh", c) == doctest::Approx(60));
        CHECK(evalCss("10dvh", c) == doctest::Approx(60));
        CHECK(evalCss("10lvw", c) == doctest::Approx(80));
        CHECK(evalCss("10vi", c) == doctest::Approx(80));
        CHECK(evalCss("10vb", c) == doctest::Approx(60));
        CHECK(evalCss("10svh", c) == doctest::Approx(60));
        CHECK(evalCss("10vmin", c) == doctest::Approx(60));
        CHECK(evalCss("10vmax", c) == doctest::Approx(80));
        CHECK(evalCss("10svmax", c) == doctest::Approx(80));
    }

    TEST_CASE("length expr: an exponent needs digits, so 1em is one em") {
        CHECK(evalCss("1em") == doctest::Approx(16));
        CHECK(evalCss("1e3px") == doctest::Approx(1000));
        CHECK(evalCss("1E-1px") == doctest::Approx(0.1));
        CHECK(evalCss("1e2em") == doctest::Approx(1600));
    }

    TEST_CASE("length expr: number forms CSS does not have are rejected") {
        CHECK_FALSE(parses("0x10px"));
        CHECK_FALSE(parses("infpx"));
        CHECK_FALSE(parses("nan"));
        CHECK_FALSE(parses("1e39px"));
        CHECK_FALSE(parses(""));
        CHECK_FALSE(parses("   "));
        CHECK_FALSE(parses("auto"));
        CHECK_FALSE(parses("12abc"));
        CHECK_FALSE(parses("12px34"));
        CHECK_FALSE(parses("10 px"));
    }

    TEST_CASE("length expr: parsing stops at the end of the view") {
        const std::string_view text = "105px";
        CHECK(evalCss(text.substr(0, 2)) == doctest::Approx(10));
        CHECK(evalCss(text.substr(0, 3)) == doctest::Approx(105));
    }

    TEST_CASE("length expr: calc evaluates sums, products and nested groups") {
        const LengthContext c{.percentBase = 220, .viewportW = 1000, .viewportH = 600};
        CHECK(evalCss("calc(100vh - 64px)", c) == doctest::Approx(536));
        CHECK(evalCss("calc((100% - 20px) / 2)", c) == doctest::Approx(100));
        CHECK(evalCss("calc(2 * 10px + -5px)", c) == doctest::Approx(15));
        CHECK(evalCss("calc(10px * 3 / 2)", c) == doctest::Approx(15));
        CHECK(evalCss("calc((2 + 1) * 10px)", c) == doctest::Approx(30));
        CHECK(evalCss("calc(((10px)))", c) == doctest::Approx(10));
        CHECK(evalCss("calc(10px + 0)", c) == doctest::Approx(10));
        CHECK(evalCss("calc(5)", c) == doctest::Approx(5));
        CHECK(evalCss("CALC(1PX + 1VW)", c) == doctest::Approx(11));
        CHECK(evalCss("calc(10px\t+\n5px)", c) == doctest::Approx(15));
        CHECK(evalCss("calc(50% + 2vw - 1rem)", c) == doctest::Approx(114));
        CHECK(evalCss("calc(1px + 2px * 3)", c) == doctest::Approx(7));
        CHECK(evalCss("calc(-1 * (2px + 3px))", c) == doctest::Approx(-5));
        CHECK(evalCss("calc(100% / 4)", c) == doctest::Approx(55));
    }

    TEST_CASE("length expr: plus and minus need whitespace on both sides") {
        CHECK(parses("calc(10px - 5px)"));
        CHECK_FALSE(parses("calc(10px -5px)"));
        CHECK_FALSE(parses("calc(10px- 5px)"));
        CHECK_FALSE(parses("calc(10px+5px)"));
        CHECK_FALSE(parses("calc(10px +)"));
        CHECK(parses("calc(10px*2)"));
    }

    TEST_CASE("length expr: invalid arithmetic is rejected") {
        CHECK_FALSE(parses("calc(10px * 2px)"));
        CHECK_FALSE(parses("calc(10px / 2px)"));
        CHECK_FALSE(parses("calc(10px / 0)"));
        CHECK_FALSE(parses("calc(10px + 5)"));
        CHECK_FALSE(parses("calc (10px)"));
        CHECK_FALSE(parses("calc(10px"));
        CHECK_FALSE(parses("calc((1px + 2px)"));
        CHECK_FALSE(parses("calc(10px))"));
        CHECK_FALSE(parses("calc(10px) 5px"));
        CHECK_FALSE(parses("calc(-(10px))"));
        CHECK_FALSE(parses("calc()"));
    }

    TEST_CASE("length expr: min, max and clamp pick their bound and reject wrong argument lists") {
        const LengthContext c{.percentBase = 400, .viewportW = 800, .viewportH = 0};
        CHECK(evalCss("min(100%, 600px)", c) == doctest::Approx(400));
        CHECK(evalCss("min(100%, 300px)", c) == doctest::Approx(300));
        CHECK(evalCss("max(1%, 10px, 2vw)", c) == doctest::Approx(16));
        CHECK(evalCss("max(1px, 2px, 3px)", c) == doctest::Approx(3));
        CHECK(evalCss("min(7px)", c) == doctest::Approx(7));
        CHECK(evalCss("min(0, 10px)", c) == doctest::Approx(0));
        CHECK(evalCss("clamp(12px, 2vw, 24px)", c) == doctest::Approx(16));
        CHECK(evalCss("clamp(12px, 1vw, 24px)", c) == doctest::Approx(12));
        CHECK(evalCss("clamp(12px, 10vw, 24px)", c) == doctest::Approx(24));
        CHECK(evalCss("clamp(30px, 1px, 20px)", c) == doctest::Approx(30));
        CHECK(evalCss("Min(1px, MAX(2px, 3px))", c) == doctest::Approx(1));

        CHECK_FALSE(parses("clamp(1px, 2px)"));
        CHECK_FALSE(parses("clamp(1px, 2px, 3px, 4px)"));
        CHECK_FALSE(parses("min()"));
        CHECK_FALSE(parses("min(10px 20px)"));
        CHECK_FALSE(parses("min(5, 10px)"));
        CHECK_FALSE(parses("minmax(1px, 2px)"));
    }

    TEST_CASE("length expr: comparisons inside sums keep their scale and sign") {
        const LengthContext c{.percentBase = 1000, .viewportW = 400, .viewportH = 0};
        CHECK(evalCss("calc(10px + min(5%, 2vw))", c) == doctest::Approx(18));
        CHECK(evalCss("calc(10px - min(5%, 2vw))", c) == doctest::Approx(2));
        CHECK(evalCss("calc((10px + min(5%, 2vw)) * 2)", c) == doctest::Approx(36));
        CHECK(evalCss("calc(-1 * max(5%, 2vw))", c) == doctest::Approx(-50));
        CHECK(evalCss("calc(min(1px, 2px) + max(3px, 4px) + 5px)", c) == doctest::Approx(10));
    }

    TEST_CASE("length expr: plain sums fold into one linear node") {
        const std::optional<LengthExpr> flat = parseLengthExpr("calc(100% - 20px + 2vw)");
        REQUIRE(flat);
        CHECK(flat->isLinear());
        CHECK(flat->args.empty());
        CHECK(flat->linear.percent == doctest::Approx(100));
        CHECK(flat->linear.px == doctest::Approx(-20));
        CHECK(flat->linear.vw == doctest::Approx(2));
        CHECK(flat->linear.usesViewport());

        const std::optional<LengthExpr> nested = parseLengthExpr("calc(10px + min(1px, 2%) + 3px)");
        REQUIRE(nested);
        CHECK(nested->kind == LengthExpr::Kind::Sum);
        CHECK(nested->linear.px == doctest::Approx(13));
        CHECK(nested->args.size() == 1);
        CHECK_FALSE(nested->linear.usesViewport());
    }

    TEST_CASE("length expr: calc nests up to 32 deep, deeper is rejected") {
        const auto nestedCalc = [](int depth) {
            std::string css;
            for (int i = 0; i < depth; ++i) css += "calc(";
            css += "1px";
            for (int i = 0; i < depth; ++i) css += ")";

            return css;
        };
        CHECK(parses(nestedCalc(32)));
        CHECK_FALSE(parses(nestedCalc(33)));
        CHECK_FALSE(parses(nestedCalc(10000)));
    }
}
