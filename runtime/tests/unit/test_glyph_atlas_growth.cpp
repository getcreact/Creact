#include "glyph_atlas_builders.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace creact::test {
    namespace {
        uint8_t patternAt(int x, int y) {
            return uint8_t(1 + (x * 7 + y * 13) % 250);
        }

        void paintPattern(GlyphAtlasStore &store, const AtlasRect &slot) {
            for (int y = 0; y < slot.h; ++y) {
                uint8_t *row = store.pixelsAt(AtlasRect{slot.x, slot.y + y, slot.w, 1});
                for (int x = 0; x < slot.w; ++x) row[x] = patternAt(x, y);
            }
        }

        bool holdsPattern(const GlyphAtlasStore &store, int left, int top, int w, int h) {
            for (int y = 0; y < h; ++y) {
                const uint8_t *row = store.pixels() + size_t(top + y) * size_t(store.stride()) + size_t(left);
                for (int x = 0; x < w; ++x) {
                    if (row[x] != patternAt(x, y)) return false;
                }
            }

            return true;
        }
    }

    TEST_CASE("glyph atlas growth: a full page doubles at the next frame and keeps every glyph") {
        GlyphAtlasStore store;
        store.allocate();
        const uint32_t cp = fillUntilOverflow(store, 1, 100);
        const size_t placed = store.glyphCount();
        REQUIRE(store.repackPending());
        CHECK(store.page().size == kAlphaPage.initialSize);

        store.beginFrame();
        CHECK(store.page().size == kAlphaPage.initialSize * 2);
        CHECK(store.glyphCount() == placed);
        CHECK(store.resetCount() == 1);
        CHECK(store.verifyNoOverlap());
        for (uint32_t kept = 1; kept < cp; ++kept) CHECK(store.find(syntheticKey(kept)) != nullptr);
        CHECK(placeSynthetic(store, cp, 100, 100));
    }

    TEST_CASE("glyph atlas growth: a grown glyph keeps its pixels and its uvs are rescaled to the new size") {
        GlyphAtlasStore store;
        store.allocate();
        const std::optional<AtlasRect> slot = store.reserve(23, 31);
        REQUIRE(slot);
        paintPattern(store, *slot);
        store.place(syntheticKey('A'), syntheticGlyph(23, 31), *slot);
        fillUntilOverflow(store, 1000, 100);

        store.beginFrame();
        const int size = store.page().size;
        REQUIRE(size == kAlphaPage.initialSize * 2);
        const Glyph *grown = store.find(syntheticKey('A'));
        REQUIRE(grown != nullptr);
        const int left = int(grown->u0 * float(size) + 0.5f);
        const int top = int(grown->v0 * float(size) + 0.5f);
        CHECK(grown->u0 == doctest::Approx(float(left) / float(size)));
        CHECK(grown->v0 == doctest::Approx(float(top) / float(size)));
        CHECK(grown->u1 == doctest::Approx(float(left + 23) / float(size)));
        CHECK(grown->v1 == doctest::Approx(float(top + 31) / float(size)));
        CHECK(store.stride() == size);
        CHECK(holdsPattern(store, left, top, 23, 31));
    }

    TEST_CASE("glyph atlas growth: an overflow mid-frame leaves the page size and earlier uvs alone until the next frame") {
        GlyphAtlasStore store;
        store.allocate();
        REQUIRE(placeSynthetic(store, 'A', 40, 40));
        const Glyph early = *store.find(syntheticKey('A'));
        fillUntilOverflow(store, 1000, 100);
        REQUIRE(store.repackPending());

        const Glyph *same = store.find(syntheticKey('A'));
        REQUIRE(same != nullptr);
        CHECK(store.page().size == kAlphaPage.initialSize);
        CHECK(same->u0 == early.u0);
        CHECK(same->v0 == early.v0);
        CHECK(same->u1 == early.u1);
        CHECK(same->v1 == early.v1);

        store.beginFrame();
        CHECK(store.page().size == kAlphaPage.initialSize * 2);
    }

    TEST_CASE("glyph atlas growth: a glyph bigger than the current page but within the max lands after a grow") {
        GlyphAtlasStore store;
        store.allocate();
        const int wide = kAlphaPage.initialSize + 40;
        CHECK_FALSE(placeSynthetic(store, 1, wide, 20));
        CHECK(store.repackPending());

        store.beginFrame();
        CHECK(store.page().size == kAlphaPage.initialSize * 2);
        CHECK(placeSynthetic(store, 1, wide, 20));
    }

    TEST_CASE("glyph atlas growth: a glyph bigger than the max page never triggers a repack") {
        GlyphAtlasStore store;
        store.allocate();
        REQUIRE(placeSynthetic(store, 1, 10, 10));
        CHECK_FALSE(placeSynthetic(store, 2, kAlphaPage.maxSize, 10));
        CHECK_FALSE(store.repackPending());
    }

    TEST_CASE("glyph atlas growth: an overflow right after a grow still asks for a retry frame, one at the max does not") {
        GlyphAtlasStore store;
        store.allocate();
        fillUntilOverflow(store, 1, 100);
        store.beginFrame();
        CHECK_FALSE(store.repackCouldHelp());

        CHECK_FALSE(placeSynthetic(store, 5000, kAlphaPage.initialSize * 2, 10));
        CHECK(store.repackCouldHelp());

        growToMax(store);
        fillUntilOverflow(store, 6000, 100);
        store.beginFrame();
        REQUIRE(store.page().size == kAlphaPage.maxSize);
        fillUntilOverflow(store, 9000, 100);
        CHECK(store.repackPending());
        CHECK_FALSE(store.repackCouldHelp());
    }

    TEST_CASE("glyph atlas growth: a remembered glyph without a slot takes no space when the atlas grows") {
        GlyphAtlasStore store;
        store.allocate();
        REQUIRE(placeSynthetic(store, 'A', 10, 10));
        Glyph layered;
        layered.valid = true;
        layered.layered = true;
        layered.w = kAlphaPage.initialSize * 2 + 100;
        layered.h = layered.w;
        store.remember(syntheticKey('B'), layered);
        CHECK_FALSE(placeSynthetic(store, 'C', kAlphaPage.initialSize + 100, 10));

        store.beginFrame();
        CHECK(store.page().size == kAlphaPage.initialSize * 2);
        CHECK(store.find(syntheticKey('A')) != nullptr);
        REQUIRE(store.find(syntheticKey('B')) != nullptr);
        CHECK(store.find(syntheticKey('B'))->u1 == 0.0f);
    }
}
