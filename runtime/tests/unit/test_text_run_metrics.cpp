#include <doctest/doctest.h>

#include "text_engine_fixture.h"

#include "layout/text_run_metrics.h"

namespace creact::test {
    namespace {
        TextRunMetrics childMetrics(VerticalAlignSpec va) {
            TextEngine e;
            TextStyle style = baseStyle();
            style.runs = {runOf(20.0f), runOf(20.0f)};
            style.runs[1].verticalAlign = va;
            style.segments = {{1, 0}, {2, 1}};

            const TextLayoutResult &r = e.run("ab", style);
            REQUIRE(r.runMetrics.size() == 2);

            return r.runMetrics[1];
        }

        float raiseOf(VerticalAlignKind kind, float value = 0.0f) {
            return childMetrics(VerticalAlignSpec{kind, value}).raise;
        }
    }

    TEST_CASE("text engine: run metrics include half leading") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.runs = {runOf(20.0f), runOf(40.0f)};
        style.runs[1].lineHeightUnit = LineHeightUnit::Multiplier;
        style.runs[1].lineHeightValue = 2.0f;
        style.segments = {{1, 0}, {2, 1}};
        const TextLayoutResult &r = e.run("ab", style);
        REQUIRE(r.runMetrics.size() == 2);
        CHECK(r.runMetrics[0].above == doctest::Approx(18.5));
        CHECK(r.runMetrics[0].below == doctest::Approx(6.5));
        CHECK(r.runMetrics[1].above == doctest::Approx(52));
        CHECK(r.runMetrics[1].below == doctest::Approx(28));
        CHECK(r.lines[0].height == doctest::Approx(80));

        style.runs[0].lineHeightUnit = LineHeightUnit::Px;
        style.runs[0].lineHeightValue = 30.0f;
        CHECK(e.run("ab", style).runMetrics[0].above == doctest::Approx(21));
    }

    TEST_CASE("text engine: vertical-align raises a run relative to its parent") {
        CHECK(raiseOf(VerticalAlignKind::Baseline) == doctest::Approx(0));
        CHECK(raiseOf(VerticalAlignKind::Sub) == doctest::Approx(-5));
        CHECK(raiseOf(VerticalAlignKind::Super) == doctest::Approx(20.0f / 3.0f + 1.0f));
        CHECK(raiseOf(VerticalAlignKind::TextTop) == doctest::Approx(-2.5));
        CHECK(raiseOf(VerticalAlignKind::TextBottom) == doctest::Approx(2.5));
        CHECK(raiseOf(VerticalAlignKind::Middle) == doctest::Approx(-1));
        CHECK(raiseOf(VerticalAlignKind::Length, 3.0f) == doctest::Approx(3));
        CHECK(raiseOf(VerticalAlignKind::Percent, 50.0f) == doctest::Approx(12.5));

        const TextRunMetrics top = childMetrics(VerticalAlignSpec{VerticalAlignKind::Top});
        CHECK(top.lineTop);
        CHECK_FALSE(top.lineBottom);
        CHECK(top.raise == doctest::Approx(0));

        const TextRunMetrics bottom = childMetrics(VerticalAlignSpec{VerticalAlignKind::Bottom});
        CHECK(bottom.lineBottom);
        CHECK_FALSE(bottom.lineTop);
    }

    TEST_CASE("text engine: nested raises add up") {
        TextEngine e;
        TextStyle style = baseStyle();
        style.runs = {runOf(20.0f), runOf(20.0f, 0), runOf(20.0f, 1)};
        style.runs[1].verticalAlign = VerticalAlignSpec{VerticalAlignKind::Length, 3.0f};
        style.runs[2].verticalAlign = VerticalAlignSpec{VerticalAlignKind::Length, 2.0f};
        style.segments = {{1, 0}, {2, 1}, {3, 2}};
        CHECK(e.run("abc", style).runMetrics[2].raise == doctest::Approx(5));
    }

    TEST_CASE("text engine: run baselines follow raise and line alignment") {
        TextLayoutResult r;
        TextLine line;
        line.top = 10.0f;
        line.height = 30.0f;
        line.baseline = 30.0f;
        CHECK(textRunBaseline(r, line, 0) == doctest::Approx(30));

        r.runMetrics.resize(4);
        r.runMetrics[1].raise = 4.0f;
        r.runMetrics[2].lineTop = true;
        r.runMetrics[2].above = 12.0f;
        r.runMetrics[3].lineBottom = true;
        r.runMetrics[3].below = 5.0f;
        CHECK(textRunBaseline(r, line, 1) == doctest::Approx(26));
        CHECK(textRunBaseline(r, line, 2) == doctest::Approx(22));
        CHECK(textRunBaseline(r, line, 3) == doctest::Approx(35));
        CHECK(textRunBaseline(r, line, 9) == doctest::Approx(30));
    }
}
