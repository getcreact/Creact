#include <doctest/doctest.h>

#include "colr_fixtures.h"

#include "render/backend/text/composite_modes.h"

#include <cstdint>
#include <optional>

namespace creact::test {
    namespace {
        struct Regions {
            Rgba sourceOnly;
            Rgba overlap;
            Rgba backdropOnly;
        };

        Regions composited(CompositeMode mode) {
            const ColrFont font(
                oneGlyph(compositePaint(solidBox(kRed), uint8_t(mode), translatePaint(250, 0, solidBox(kBlue)))));
            const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
            REQUIRE(bitmap);

            return Regions{pixel(*bitmap, 3, -7), pixel(*bitmap, 8, -7), pixel(*bitmap, 13, -7)};
        }

        constexpr Rgba kRedPixel{255, 0, 0, 255};
        constexpr Rgba kBluePixel{0, 0, 255, 255};
        constexpr Rgba kClearPixel{0, 0, 0, 0};
    }

    TEST_CASE("colr composite: source over and destination over pick which paint stays on top") {
        CHECK(composited(CompositeMode::SrcOver).overlap == kRedPixel);
        CHECK(composited(CompositeMode::DestOver).overlap == kBluePixel);
    }

    TEST_CASE("colr composite: source in keeps the source only where the backdrop is") {
        const Regions r = composited(CompositeMode::SrcIn);

        CHECK(r.sourceOnly == kClearPixel);
        CHECK(r.overlap == kRedPixel);
        CHECK(r.backdropOnly == kClearPixel);
    }

    TEST_CASE("colr composite: destination out cuts the source shape out of the backdrop") {
        const Regions r = composited(CompositeMode::DestOut);

        CHECK(r.sourceOnly == kClearPixel);
        CHECK(r.overlap == kClearPixel);
        CHECK(r.backdropOnly == kBluePixel);
    }

    TEST_CASE("colr composite: xor keeps both paints except where they overlap") {
        const Regions r = composited(CompositeMode::Xor);

        CHECK(r.sourceOnly == kRedPixel);
        CHECK(r.overlap == kClearPixel);
        CHECK(r.backdropOnly == kBluePixel);
    }

    TEST_CASE("colr composite: clear leaves nothing") {
        const Regions r = composited(CompositeMode::Clear);

        CHECK(r.sourceOnly == kClearPixel);
        CHECK(r.overlap == kClearPixel);
        CHECK(r.backdropOnly == kClearPixel);
    }

    TEST_CASE("colr composite: separable blend modes mix channels only where both paints are") {
        const Regions multiply = composited(CompositeMode::Multiply);
        CHECK(multiply.sourceOnly == kRedPixel);
        CHECK(multiply.overlap == Rgba{0, 0, 0, 255});
        CHECK(multiply.backdropOnly == kBluePixel);

        CHECK(composited(CompositeMode::Screen).overlap == Rgba{255, 0, 255, 255});
        CHECK(composited(CompositeMode::Plus).overlap == Rgba{255, 0, 255, 255});
        CHECK(composited(CompositeMode::Difference).overlap == Rgba{255, 0, 255, 255});
    }

    TEST_CASE("colr composite: hue takes the source hue at the backdrop's saturation and luminosity") {
        const Rgba overlap = composited(CompositeMode::Hue).overlap;

        CHECK(overlap[0] == doctest::Approx(94).epsilon(0.05));
        CHECK(overlap[1] == 0);
        CHECK(overlap[2] == 0);
        CHECK(overlap[3] == 255);
    }

    TEST_CASE("colr composite: luminosity keeps the backdrop colour at the source luminosity") {
        const LayerPixel grey{0.5f, 0.5f, 0.5f, 1.0f};
        const LayerPixel red{1.0f, 0.0f, 0.0f, 1.0f};

        const LayerPixel out = composite(grey, red, CompositeMode::Luminosity);
        CHECK(0.3f * out.r + 0.59f * out.g + 0.11f * out.b == doctest::Approx(0.5f).epsilon(0.01));
        CHECK(out.r > out.g);
        CHECK(out.a == doctest::Approx(1.0f));
    }

    TEST_CASE("colr composite: an unknown composite mode paints nothing") {
        const ColrFont font(oneGlyph(compositePaint(solidBox(kRed), 200, solidBox(kBlue))));

        const std::optional<RgbaGlyphBitmap> bitmap = font.draw();
        CHECK_FALSE(bitmap);
    }
}
