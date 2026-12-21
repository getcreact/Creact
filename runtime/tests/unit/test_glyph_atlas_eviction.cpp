#include "glyph_atlas_builders.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>

namespace creact::test {
    namespace {
        uint32_t fillToMax(GlyphAtlasStore &store, int side) {
            uint32_t cp = fillUntilOverflow(store, 1, side);
            while (store.canGrow()) {
                store.beginFrame();
                cp = fillUntilOverflow(store, cp, side);
            }

            return cp;
        }
    }

    TEST_CASE("glyph atlas eviction: glyphs are only evicted once the page has reached its max size") {
        GlyphAtlasStore store;
        store.allocate();
        uint32_t cp = fillUntilOverflow(store, 1, 100);
        size_t kept = store.glyphCount();
        while (store.canGrow()) {
            store.beginFrame();
            CHECK(store.glyphCount() == kept);
            cp = fillUntilOverflow(store, cp, 100);
            kept = store.glyphCount();
        }

        REQUIRE(store.page().size == kAlphaPage.maxSize);
        store.beginFrame();
        CHECK(store.page().size == kAlphaPage.maxSize);
        CHECK(store.glyphCount() < kept);
    }

    TEST_CASE("glyph atlas eviction: an overflow at the max size evicts the least recently used at the next frame") {
        GlyphAtlasStore store;
        store.allocate();
        const int side = kAlphaPage.maxSize / 5;
        const uint32_t cp = fillToMax(store, side);
        const size_t full = store.glyphCount();
        const uint32_t growths = store.resetCount();
        REQUIRE(store.repackPending());
        CHECK(store.find(syntheticKey(1)) != nullptr);
        CHECK(store.glyphCount() == full);

        store.beginFrame();
        CHECK(store.resetCount() == growths + 1);
        CHECK(store.page().size == kAlphaPage.maxSize);
        CHECK(store.glyphCount() < full);
        CHECK(store.find(syntheticKey(1)) != nullptr);
        CHECK(store.verifyNoOverlap());
        CHECK(placeSynthetic(store, cp, side, side));
    }

    TEST_CASE("glyph atlas eviction: with too few glyphs to evict the next frame starts empty") {
        GlyphAtlasStore store;
        store.allocate();
        growToMax(store);
        const int big = kAlphaPage.maxSize * 15 / 16;
        REQUIRE(placeSynthetic(store, 1, big, big));
        CHECK_FALSE(placeSynthetic(store, 2, big, big));

        store.beginFrame();
        CHECK(store.glyphCount() == 0);
        CHECK(placeSynthetic(store, 2, big, big));
    }

    TEST_CASE("glyph atlas eviction: after a repack the used area covers every kept glyph") {
        GlyphAtlasStore store;
        store.allocate();
        const uint32_t cp = fillToMax(store, kAlphaPage.maxSize / 5);

        store.beginFrame();
        REQUIRE(store.dirtyRects().size() == 1);
        const AtlasRect &used = store.dirtyRects().front();
        const float side = float(store.page().size);
        CHECK(used.h > 0);
        CHECK(used.h <= store.page().size);
        for (uint32_t kept = 1; kept < cp; ++kept) {
            const Glyph *glyph = store.find(syntheticKey(kept));
            if (glyph) CHECK(glyph->v1 * side <= float(used.h));
        }
    }
}
