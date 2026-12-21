#include <doctest/doctest.h>

#include "decoration_fixtures.h"
#include "paint_key_fixture.h"
#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/text_decorations.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        struct VerticalExtent {
            float top = 1e9f;
            float bottom = -1e9f;
        };

        VerticalExtent extentOf(const std::vector<DecorationRect> &rects) {
            VerticalExtent e;
            for (const DecorationRect &r: rects) {
                e.top = std::min(e.top, r.y);
                e.bottom = std::max(e.bottom, r.y + r.h);
            }

            return e;
        }

        std::array<float, 4> strokeEdgesAtCrestAndTrough(const DecorationRect &r) {
            const float centre = r.y + r.h * 0.5f;
            const float halfStroke = r.wave.thickness * 0.5f;
            const float crest = centre - r.wave.amplitude;
            const float trough = centre + r.wave.amplitude;

            return {crest - halfStroke, crest + halfStroke, trough - halfStroke, trough + halfStroke};
        }

        float pixelsFromGrid(float y, float pixel) {
            const float pixels = y / pixel;

            return std::abs(pixels - std::round(pixels));
        }
    }

    TEST_CASE("decoration waves: a wavy overline stays above the line, a wavy line-through is centred") {
        const AppliedDecoration d = styled(DecorationStyle::Wavy);
        const VerticalExtent over = extentOf(rectsOf(d, DecorationLines::Overline, fontMetrics(), 0.0f, 24.0f));
        CHECK(over.bottom <= 35.0f + 1e-4f);
        CHECK(over.top < 34.0f);

        const VerticalExtent through = extentOf(rectsOf(d, DecorationLines::LineThrough, fontMetrics(), 0.0f, 24.0f));
        CHECK((through.top + through.bottom) * 0.5f == doctest::Approx(44.0f).epsilon(0.01));
        CHECK(through.bottom - through.top > 4.0f);
    }

    TEST_CASE("decoration waves: a wavy line is one rect around its wave, which carries amplitude, wavelength and thickness") {
        const std::vector<DecorationRect> rects = rectsOf(styled(DecorationStyle::Wavy), DecorationLines::Underline,
                                                          fontMetrics(), 10.0f, 70.0f);
        REQUIRE(rects.size() == 1);
        const DecorationRect &wave = rects[0];
        REQUIRE(wave.wavy());
        CHECK(wave.wave.thickness == doctest::Approx(1.0f));
        CHECK(wave.wave.amplitude == doctest::Approx(1.0f));
        CHECK(wave.wave.wavelength == doctest::Approx(6.0f));
        CHECK(wave.x == doctest::Approx(10.0f));
        CHECK(wave.w == doctest::Approx(60.0f));
        CHECK(wave.h == doctest::Approx(2.0f * 1.0f + 1.0f));

        CHECK_FALSE(rectsOf(styled(DecorationStyle::Solid), DecorationLines::Underline, fontMetrics())[0].wavy());
    }

    TEST_CASE("decoration waves: a wavy line's crests and troughs end on whole device pixels, like a solid line") {
        const AppliedDecoration d = styled(DecorationStyle::Wavy);
        for (const float pixel: {1.0f, 0.5f}) {
            for (const DecorationLines line:
                 {DecorationLines::Underline, DecorationLines::Overline, DecorationLines::LineThrough}) {
                const std::vector<DecorationRect> rects = rectsOf(d, line, fontMetrics(), 0.0f, 100.0f, pixel);
                REQUIRE(rects.size() == 1);
                INFO("pixel " << pixel << ", line " << int(line));
                for (const float edge: strokeEdgesAtCrestAndTrough(rects[0])) {
                    CHECK(pixelsFromGrid(edge, pixel) == doctest::Approx(0.0f));
                }
            }
        }
    }

    TEST_CASE("decoration waves: a wavy underline draws as one wave box, a device pixel taller on each side for its soft edge") {
        PaintKeyFixture f;
        f.add(f.root,
              R"({"width":100,"height":20,"textValue":"abcd","fontSize":10,"textDecorationLine":"underline",)"
              R"("textDecorationStyle":"wavy"})",
              PrimitiveType::Text);
        f.settle();
        FixedGlyphSource glyphs;
        DrawList list;
        list.build(f.root, nullResolver, &glyphs, 2.0f);

        std::vector<BoxInstance> waves;
        for (const BoxInstance &b: list.boxes()) {
            if (b.gradMode > 0.0f) waves.push_back(b);
        }

        REQUIRE(waves.size() == 1);
        const BoxInstance &wave = waves[0];
        CHECK(list.boxes().size() == 1);
        CHECK(wave.gradDirX > 0.0f);
        CHECK(wave.gradDirY > 0.0f);
        CHECK(wave.h == doctest::Approx(2.0f * wave.gradDirX + wave.gradStop0 + 1.0f));
    }

    TEST_CASE("decoration waves: an offset wavy underline hangs below the baseline") {
        AppliedDecoration d = styled(DecorationStyle::Wavy);
        d.underlineOffset = DecorationLength{DecorationLength::Kind::Px, 4.0f};
        const std::vector<DecorationRect> rects = rectsOf(d, DecorationLines::Underline, fontMetrics(), 0.0f, 20.0f);
        REQUIRE(rects.size() == 1);

        const VerticalExtent extent = extentOf(rects);
        CHECK(extent.top >= 50.0f);
        CHECK(extent.bottom - extent.top > 2.0f);
    }
}
