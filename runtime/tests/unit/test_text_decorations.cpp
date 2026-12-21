#include <doctest/doctest.h>

#include "decoration_fixtures.h"

#include "render/backend/draw/text_decorations.h"

#include <vector>

namespace creact::test {
    TEST_CASE("decorations: font metric fallbacks derive from the font size") {
        const AppliedDecoration d;
        const DecorationMetrics m = emptyMetrics(28.0f);
        CHECK(decorationThickness(d, DecorationLines::Underline, m, 1.0f) == doctest::Approx(2.0f));

        const std::vector<DecorationRect> under = rectsOf(d, DecorationLines::Underline, m);
        REQUIRE(under.size() == 1);
        CHECK(under[0].y == doctest::Approx(52.0f));

        const std::vector<DecorationRect> through = rectsOf(d, DecorationLines::LineThrough, m);
        REQUIRE(through.size() == 1);
        CHECK(through[0].y == doctest::Approx(41.0f));

        DecorationMetrics withXHeight = m;
        withXHeight.xHeight = 10.0f;
        CHECK(rectsOf(d, DecorationLines::LineThrough, withXHeight)[0].y == doctest::Approx(44.0f));
    }

    TEST_CASE("decorations: half-pixel devices snap thickness and position to half pixels") {
        const AppliedDecoration d;
        DecorationMetrics m = fontMetrics();
        m.underlineThickness = 1.3f;
        m.underlinePosition = 2.2f;
        CHECK(decorationThickness(d, DecorationLines::Underline, m, 0.5f) == doctest::Approx(1.5f));

        const std::vector<DecorationRect> rects = rectsOf(d, DecorationLines::Underline, m, 0.0f, 100.0f, 0.5f);
        REQUIRE(rects.size() == 1);
        CHECK(rects[0].y == doctest::Approx(51.5f));

        m.underlineThickness = 0.2f;
        CHECK(decorationThickness(d, DecorationLines::Underline, m, 0.5f) == doctest::Approx(0.5f));
    }

    TEST_CASE("decorations: an underline-offset in percent of the font size or in negative pixels places the underline that far below the baseline") {
        AppliedDecoration d;
        d.underlineOffset = DecorationLength{DecorationLength::Kind::Percent, 20.0f};
        CHECK(rectsOf(d, DecorationLines::Underline, fontMetrics())[0].y == doctest::Approx(54.0f));

        d.underlineOffset = DecorationLength{DecorationLength::Kind::Px, -3.0f};
        CHECK(rectsOf(d, DecorationLines::Underline, fontMetrics())[0].y == doctest::Approx(47.0f));
    }

    TEST_CASE("decorations: a double overline grows upward from the overline top") {
        const std::vector<DecorationRect> rects = rectsOf(styled(DecorationStyle::Double), DecorationLines::Overline,
                                                          fontMetrics());
        REQUIRE(rects.size() == 2);
        CHECK(rects[0].y == doctest::Approx(32.0f));
        CHECK(rects[1].y == doctest::Approx(34.0f));
    }

    TEST_CASE("decorations: a double line-through is centred on the single line") {
        const std::vector<DecorationRect> rects = rectsOf(styled(DecorationStyle::Double), DecorationLines::LineThrough,
                                                          fontMetrics());
        REQUIRE(rects.size() == 2);
        CHECK(rects[0].y == doctest::Approx(41.0f));
        CHECK(rects[1].y == doctest::Approx(45.0f));
        CHECK((rects[0].y + rects[1].y + rects[1].h) * 0.5f == doctest::Approx(44.0f));
    }

    TEST_CASE("decorations: the last dot and dash are clipped at the line end") {
        const std::vector<DecorationRect> dots = rectsOf(styled(DecorationStyle::Dotted), DecorationLines::Underline,
                                                         fontMetrics(), 0.0f, 8.5f);
        REQUIRE(dots.size() == 5);
        CHECK(dots.back().x == doctest::Approx(8.0f));
        CHECK(dots.back().w == doctest::Approx(0.5f));

        const std::vector<DecorationRect> dashes = rectsOf(styled(DecorationStyle::Dashed), DecorationLines::Underline,
                                                           fontMetrics(), 0.0f, 12.0f);
        REQUIRE(dashes.size() == 3);
        CHECK(dashes.back().x == doctest::Approx(10.0f));
        CHECK(dashes.back().w == doctest::Approx(2.0f));
    }

    TEST_CASE("decorations: an empty range or a zero pixel size adds nothing") {
        const AppliedDecoration d;
        CHECK(rectsOf(d, DecorationLines::Underline, fontMetrics(), 10.0f, 10.0f).empty());
        CHECK(rectsOf(d, DecorationLines::Underline, fontMetrics(), 20.0f, 10.0f).empty());
        CHECK(rectsOf(d, DecorationLines::Underline, fontMetrics(), 0.0f, 100.0f, 0.0f).empty());
    }

    TEST_CASE("decorations: far-right coordinates keep the whole wave and every dot") {
        const float x0 = 1.0e8f;
        const std::vector<DecorationRect> wavy = rectsOf(styled(DecorationStyle::Wavy), DecorationLines::Underline,
                                                         fontMetrics(), x0, x0 + 16.0f, 0.5f);
        REQUIRE(wavy.size() == 1);
        CHECK(wavy[0].x == doctest::Approx(x0));
        CHECK(wavy[0].w == doctest::Approx(16.0f));

        const std::vector<DecorationRect> dots = rectsOf(styled(DecorationStyle::Dotted), DecorationLines::Underline,
                                                         fontMetrics(), x0, x0 + 16.0f, 0.5f);
        CHECK(dots.size() == 8);
    }

    TEST_CASE("decorations: thickness and position follow the declaring box's font size") {
        AppliedDecoration d;
        d.fontSize = 40.0f;
        const std::vector<DecorationRect> rects = rectsOf(d, DecorationLines::Underline, fontMetrics());
        REQUIRE(rects.size() == 1);
        CHECK(rects[0].h == doctest::Approx(2.0f));
        CHECK(rects[0].y == doctest::Approx(53.0f));

        CHECK(decorationThickness(d, DecorationLines::Underline, emptyMetrics(14.0f), 1.0f) == doctest::Approx(3.0f));
    }

    TEST_CASE("decorations: each line sits at its font position with its font thickness") {
        const AppliedDecoration d;
        const std::vector<DecorationRect> under = rectsOf(d, DecorationLines::Underline, fontMetrics());
        REQUIRE(under.size() == 1);
        CHECK(under[0].w == doctest::Approx(100.0f));
        CHECK(under[0].h == doctest::Approx(1.0f));
        CHECK(under[0].y > 50.0f);

        const std::vector<DecorationRect> through = rectsOf(d, DecorationLines::LineThrough, fontMetrics());
        REQUIRE(through.size() == 1);
        CHECK(through[0].h == doctest::Approx(2.0f));
        CHECK(through[0].y == doctest::Approx(43.0f));

        const std::vector<DecorationRect> over = rectsOf(d, DecorationLines::Overline, fontMetrics());
        REQUIRE(over.size() == 1);
        CHECK(over[0].y == doctest::Approx(34.0f));
    }

    TEST_CASE("decorations: an explicit thickness and underline offset override the font's") {
        AppliedDecoration d;
        d.thickness = DecorationLength{DecorationLength::Kind::Px, 3.0f};
        d.underlineOffset = DecorationLength{DecorationLength::Kind::Px, 4.0f};
        const std::vector<DecorationRect> rects = rectsOf(d, DecorationLines::Underline, fontMetrics());
        REQUIRE(rects.size() == 1);
        CHECK(rects[0].y == doctest::Approx(54.0f));
        CHECK(rects[0].h == doctest::Approx(3.0f));

        d.thickness = DecorationLength{DecorationLength::Kind::Percent, 10.0f};
        CHECK(decorationThickness(d, DecorationLines::Underline, fontMetrics(), 1.0f) == doctest::Approx(2.0f));
    }

    TEST_CASE("decorations: double draws two separate lines, dotted round dots and dashed three pixel dashes") {
        const std::vector<DecorationRect> lines = rectsOf(styled(DecorationStyle::Double), DecorationLines::Underline,
                                                          fontMetrics());
        REQUIRE(lines.size() == 2);
        CHECK(lines[1].y > lines[0].y + lines[0].h);

        const std::vector<DecorationRect> dots = rectsOf(styled(DecorationStyle::Dotted), DecorationLines::Underline,
                                                         fontMetrics(), 0.0f, 10.0f);
        REQUIRE(dots.size() == 5);
        CHECK(dots[0].radius == doctest::Approx(0.5f));

        const std::vector<DecorationRect> dashes = rectsOf(styled(DecorationStyle::Dashed), DecorationLines::Underline,
                                                           fontMetrics(), 0.0f, 50.0f);
        REQUIRE(dashes.size() == 10);
        CHECK(dashes[0].w == doctest::Approx(3.0f));
    }
}
