#include "glyph_atlas_builders.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>

namespace creact::test {
    TEST_CASE("glyph atlas store: a new store starts at the page's initial size") {
        GlyphAtlasStore store;
        CHECK(store.page().size == 0);

        store.allocate();
        CHECK(store.page().size == kAlphaPage.initialSize);
        CHECK(store.stride() == kAlphaPage.initialSize);
        CHECK(store.canGrow());
    }

    TEST_CASE("glyph atlas store: glyphs pack without overlapping") {
        GlyphAtlasStore store;
        store.allocate();
        for (uint32_t cp = 32; cp < 32 + 250; ++cp) {
            REQUIRE(placeSynthetic(store, cp, 6 + int(cp % 6), 10 + int(cp % 4)));
        }

        CHECK(store.glyphCount() == 250);
        CHECK(store.dirtyRects().size() == 250);
        CHECK(store.resetCount() == 0);
        CHECK(store.verifyNoOverlap());
    }

    TEST_CASE("glyph atlas store: finding a glyph bumps its access tick") {
        GlyphAtlasStore store;
        store.allocate();
        REQUIRE(placeSynthetic(store, 'A', 10, 14));
        REQUIRE(placeSynthetic(store, 'B', 10, 14));
        const uint64_t before = store.lastAccessTick(syntheticKey('A'));
        REQUIRE(before != 0);
        CHECK(store.lastAccessTick(syntheticKey('B')) > before);

        REQUIRE(store.find(syntheticKey('A')) != nullptr);
        CHECK(store.lastAccessTick(syntheticKey('A')) > store.lastAccessTick(syntheticKey('B')));
    }

    TEST_CASE("glyph atlas store: a placed glyph is uploaded together with its gutter") {
        GlyphAtlasStore store;
        store.allocate();
        const std::optional<AtlasRect> slot = store.reserve(10, 14);
        REQUIRE(slot);
        store.place(syntheticKey('A'), syntheticGlyph(10, 14), *slot);

        REQUIRE(store.dirtyRects().size() == 1);
        const AtlasRect &dirty = store.dirtyRects().front();
        constexpr int kGutter = GlyphAtlasStore::kGutter;
        CHECK(dirty.x == slot->x - kGutter);
        CHECK(dirty.y == slot->y - kGutter);
        CHECK(dirty.w == slot->w + kGutter * 2);
        CHECK(dirty.h == slot->h + kGutter * 2);
    }

    TEST_CASE("glyph atlas store: the used area spans only the rows that hold glyphs") {
        GlyphAtlasStore store;
        store.allocate();
        REQUIRE(placeSynthetic(store, 'A', 10, 14));
        REQUIRE(placeSynthetic(store, 'B', 12, 20));

        store.markUsedAreaDirty();
        REQUIRE(store.dirtyRects().size() == 1);
        const AtlasRect &used = store.dirtyRects().front();
        CHECK(used.x == 0);
        CHECK(used.y == 0);
        CHECK(used.w == store.page().size);
        CHECK(used.h == 20 + GlyphAtlasStore::kGutter * 2);
    }

    TEST_CASE("glyph atlas store: an empty atlas has no used area to upload") {
        GlyphAtlasStore store;
        store.allocate();

        store.markUsedAreaDirty();
        CHECK_FALSE(store.dirty());
    }
}
