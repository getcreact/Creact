#include "recording_atlas.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"
#include "render/text_metrics.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>

namespace creact::test {
    namespace {
        struct Overflow {
            int size = 0;
            uint32_t cp = 0;
        };

        std::optional<Overflow> firstOverflow(FontAtlas &atlas, int firstSize, int lastSize) {
            for (int size = firstSize; size <= lastSize; ++size) {
                for (uint32_t cp = U'A'; cp <= U'Z'; ++cp) {
                    if (!glyphOf(atlas, "", float(size), 400, cp).hasInk()) return Overflow{size, cp};
                }
            }

            return std::nullopt;
        }

        bool fillUntilOverflow(FontAtlas &atlas, int firstSize) {
            return firstOverflow(atlas, firstSize, firstSize + 400).has_value();
        }
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font atlas overflow: a full atlas defers its repack to the next frame") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph early = glyphOf(atlas, "", 64.0f, 400, U'C');
        REQUIRE(early.valid);
        atlas.flush();

        const std::optional<Overflow> overflow = firstOverflow(atlas, 240, 400);
        REQUIRE(overflow);

        const Glyph stillCached = glyphOf(atlas, "", 64.0f, 400, U'C');
        CHECK(stillCached.valid);
        CHECK(stillCached.u0 == doctest::Approx(early.u0));
        CHECK(stillCached.v0 == doctest::Approx(early.v0));
        CHECK(stillCached.u1 == doctest::Approx(early.u1));
        CHECK(stillCached.v1 == doctest::Approx(early.v1));

        atlas.beginFrame();

        const Glyph afterRepack = glyphOf(atlas, "", float(overflow->size), 400, overflow->cp);
        CHECK(afterRepack.valid);
        CHECK(afterRepack.hasInk());
    }

    TEST_CASE("font atlas overflow: a glyph that misses a full atlas still advances the pen") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const std::optional<Overflow> overflow = firstOverflow(atlas, 240, 400);
        REQUIRE(overflow);

        const Glyph missed = glyphOf(atlas, "", float(overflow->size), 400, overflow->cp);
        const GlyphMetrics metrics = atlas.glyphMetrics(atlas.findFont("", 400), float(overflow->size), 400,
                                                        overflow->cp);
        REQUIRE(metrics.valid);
        CHECK(missed.valid);
        CHECK_FALSE(missed.hasInk());
        CHECK(missed.advance == doctest::Approx(metrics.advance));
        CHECK(atlas.wantsRetryFrame());
    }

    TEST_CASE("font atlas overflow: at full size, a frame that overflows again right after a repack does not ask for "
          "another") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        int firstSize = 240;
        for (int grows = 0; grows < 4 && atlas.store().page().size < kAlphaPage.maxSize; ++grows) {
            REQUIRE(fillUntilOverflow(atlas, firstSize));
            atlas.beginFrame();
            firstSize += 20;
        }
        REQUIRE(atlas.store().page().size == kAlphaPage.maxSize);
        atlas.beginFrame();
        REQUIRE(fillUntilOverflow(atlas, firstSize));
        REQUIRE(atlas.wantsRetryFrame());

        atlas.beginFrame();
        REQUIRE(fillUntilOverflow(atlas, firstSize + 460));

        CHECK_FALSE(atlas.wantsRetryFrame());
    }

    TEST_CASE("font atlas overflow: a glyph larger than the biggest page is rejected without asking for a retry") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        const Glyph g = glyphOf(atlas, "", 6000.0f, 400, U'W');
        CHECK_FALSE(g.valid);
        CHECK_FALSE(atlas.wantsRetryFrame());
    }

    TEST_SUITE_END();
}
