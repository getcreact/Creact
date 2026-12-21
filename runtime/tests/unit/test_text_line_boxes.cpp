#include <doctest/doctest.h>

#include "layout/text_line_boxes.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        TextRunMetrics runMetrics(float above, float below, float raise = 0.0f) {
            TextRunMetrics m;
            m.above = above;
            m.below = below;
            m.raise = raise;

            return m;
        }

        TextLayoutResult twoLines(std::vector<uint16_t> secondLineRuns) {
            TextLayoutResult r;
            r.chars.resize(2 + secondLineRuns.size());
            for (size_t i = 0; i < secondLineRuns.size(); ++i) r.chars[2 + i].run = secondLineRuns[i];

            r.lines.resize(2);
            r.lines[0].first = 0;
            r.lines[0].last = 2;
            r.lines[1].first = 2;
            r.lines[1].last = uint32_t(r.chars.size());

            return r;
        }
    }

    TEST_CASE("text line boxes: one run stacks equal lines") {
        TextLayoutResult r = twoLines({0, 0});
        r.runMetrics = {runMetrics(8, 4)};
        stackTextLineBoxes(r);
        CHECK(r.lines[0].top == doctest::Approx(0));
        CHECK(r.lines[0].height == doctest::Approx(12));
        CHECK(r.lines[0].baseline == doctest::Approx(8));
        CHECK(r.lines[1].top == doctest::Approx(12));
        CHECK(r.lines[1].baseline == doctest::Approx(20));
        CHECK(r.height == doctest::Approx(24));
    }

    TEST_CASE("text line boxes: a bigger run only grows the line it is on") {
        TextLayoutResult r = twoLines({1});
        r.runMetrics = {runMetrics(8, 4), runMetrics(12, 6)};
        stackTextLineBoxes(r);
        CHECK(r.lines[0].height == doctest::Approx(12));
        CHECK(r.lines[1].height == doctest::Approx(18));
        CHECK(r.lines[1].baseline == doctest::Approx(24));
    }

    TEST_CASE("text line boxes: a raised run grows the space above") {
        TextLayoutResult r = twoLines({1});
        r.runMetrics = {runMetrics(8, 4), runMetrics(8, 4, 3)};
        stackTextLineBoxes(r);
        CHECK(r.lines[1].height == doctest::Approx(15));
        CHECK(r.lines[1].baseline - r.lines[1].top == doctest::Approx(11));
    }

    TEST_CASE("text line boxes: top and bottom aligned runs keep the baseline") {
        TextLayoutResult top = twoLines({1});
        top.runMetrics = {runMetrics(8, 4), runMetrics(14, 6)};
        top.runMetrics[1].lineTop = true;
        stackTextLineBoxes(top);
        CHECK(top.lines[1].height == doctest::Approx(20));
        CHECK(top.lines[1].baseline - top.lines[1].top == doctest::Approx(8));

        TextLayoutResult bottom = twoLines({1});
        bottom.runMetrics = {runMetrics(8, 4), runMetrics(14, 6)};
        bottom.runMetrics[1].lineBottom = true;
        stackTextLineBoxes(bottom);
        CHECK(bottom.lines[1].height == doctest::Approx(20));
        CHECK(bottom.lines[1].baseline - bottom.lines[1].top == doctest::Approx(16));
    }

    TEST_CASE("text line boxes: unknown runs are ignored") {
        TextLayoutResult r = twoLines({7});
        r.runMetrics = {runMetrics(8, 4)};
        stackTextLineBoxes(r);
        CHECK(r.lines[1].height == doctest::Approx(12));
    }

    TEST_CASE("text line boxes: no run metrics leaves heights at zero") {
        TextLayoutResult r = twoLines({0});
        r.height = 5.0f;
        stackTextLineBoxes(r);
        CHECK(r.lines[0].height == doctest::Approx(0));
        CHECK(r.height == doctest::Approx(0));
    }
}
