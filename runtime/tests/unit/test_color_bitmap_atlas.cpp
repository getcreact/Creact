#include <doctest/doctest.h>

#include "emoji_font_fixtures.h"
#include "font_test_support.h"
#include "recording_atlas.h"
#include "text_draw_fixtures.h"

#include "render/backend/draw/text_emitter.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace creact::test {
    namespace {
        struct EmojiAtlas {
            FontMemoryAssets assets;
            RecordingAtlas atlas;
            void *stack = nullptr;

            explicit EmojiAtlas(const std::vector<StrikeImage> &strikes = {grinStrike(64)}) {
                assets.put(kDefaultFontAsset, cbdtEmojiFont(strikes));
                REQUIRE(atlas.loadFonts(assets));
                stack = atlas.findFont("", 400);
            }

            Glyph grin(float size, int phase = 0) { return atlas.glyph(stack, size, 400, kGrinning, phase); }
        };

        bool placeSquare(GlyphAtlasStore &store, int id, int side) {
            const std::optional<AtlasRect> slot = store.reserve(side, side);
            if (!slot) return false;

            Glyph metrics;
            metrics.valid = true;
            metrics.color = true;
            metrics.w = side;
            metrics.h = side;
            store.place(GlyphKey{nullptr, 16, id}, metrics, *slot);

            return true;
        }
    }

    TEST_CASE("font atlas: measuring an emoji does not create the colour page") {
        EmojiAtlas f;

        const GlyphMetrics metrics = f.atlas.glyphMetrics(f.stack, 32.0f, 400, kGrinning);
        CHECK(metrics.valid);
        CHECK(metrics.advance == doctest::Approx(600.0f * 32.0f / 1000.0f));
        CHECK_FALSE(f.atlas.colorStore().allocated());

        f.atlas.flush();
        CHECK(f.atlas.colorStorageCalls == 0);
    }

    TEST_CASE("font atlas: a bitmap emoji is packed into the colour page, scaled down from the closest strike") {
        EmojiAtlas f({grinStrike(64), grinStrike(128)});

        const Glyph grin = f.grin(32.0f);
        REQUIRE(grin.valid);
        CHECK(grin.color);
        CHECK_FALSE(grin.layered);
        CHECK(grin.w == 32);
        CHECK(grin.h == 32);
        CHECK(grin.bearingY == 7 - 32);
        REQUIRE(f.atlas.colorStore().allocated());
        const uint8_t *pixel = centerPixelOf(f.atlas.colorStore(), grin);
        CHECK(pixel[0] == 255);
        CHECK(pixel[1] == 0);
        CHECK(pixel[3] == 255);
        CHECK_FALSE(f.atlas.glyph(f.stack, 32.0f, 400, U'A', 0).color);

        f.atlas.flush();
        CHECK(f.atlas.colorStorageCalls == 1);
        CHECK(f.atlas.colorUploadCalls == 1);
    }

    TEST_CASE("font atlas: a colour glyph is stored once for every subpixel phase") {
        EmojiAtlas f;

        const Glyph first = f.grin(24.0f, 0);
        const Glyph shifted = f.grin(24.0f, 3);
        CHECK(shifted.u0 == first.u0);
        CHECK(shifted.v0 == first.v0);
        CHECK(f.atlas.colorStore().glyphCount() == 1);
    }

    TEST_CASE("font atlas: translucent strike pixels are stored premultiplied") {
        EmojiAtlas f({grinStrike(32, Rgba8{200, 100, 0, 128})});

        const uint8_t *pixel = centerPixelOf(f.atlas.colorStore(), f.grin(32.0f));
        CHECK(pixel[0] == 100);
        CHECK(pixel[1] == 50);
        CHECK(pixel[3] == 128);
    }

    TEST_CASE("font atlas: unloading fonts releases the colour page with the alpha page") {
        EmojiAtlas f;
        REQUIRE(f.grin(32.0f).color);
        f.atlas.flush();

        f.atlas.unloadFonts();
        CHECK_FALSE(f.atlas.colorStore().allocated());
        CHECK_FALSE(f.atlas.store().allocated());
        CHECK(f.atlas.releaseCalls == 2);
    }

    TEST_CASE("glyph atlas store: the colour page holds four bytes a pixel, grows to its max, then evicts the least "
          "recently used") {
        GlyphAtlasStore store(kColorPage);
        store.allocate();
        CHECK(store.stride() == kColorPage.initialSize * 4);

        int placed = 0;
        for (;;) {
            while (placeSquare(store, placed, 200)) ++placed;
            if (!store.canGrow()) break;

            store.beginFrame();
        }

        CHECK(store.stride() == kColorPage.maxSize * 4);
        REQUIRE(placed >= int(GlyphAtlasStore::kMinEntriesToEvict));
        const uint32_t growths = store.resetCount();
        CHECK(store.repackPending());
        REQUIRE(store.find(GlyphKey{nullptr, 16, 0}) != nullptr);

        store.beginFrame();
        CHECK(store.resetCount() == growths + 1);
        CHECK(store.glyphCount() < size_t(placed));
        CHECK(store.find(GlyphKey{nullptr, 16, 0}) != nullptr);
        CHECK(store.find(GlyphKey{nullptr, 16, 1}) == nullptr);
        CHECK(store.verifyNoOverlap());
        CHECK(placeSquare(store, placed, 200));
    }

    TEST_CASE("text emitter: a colour emoji keeps its own colours at the run opacity; a shadow draws its silhouette") {
        EmojiAtlas f;
        TextEmitter emitter;
        emitter.begin(&f.atlas, 1.0f, 1.0f);
        PrimitiveNode n = makeTextNode("\xF0\x9F\x98\x80");
        n.paint.textColor = Color{0.0f, 0.0f, 1.0f, 1.0f};
        ShadowSpec &shadow = n.paint.editTextShadow()[0];
        shadow.present = true;
        shadow.offsetX = 2.0f;
        shadow.r = 0.25f;
        shadow.a = 0.5f;
        DrawBuffers out;
        emitter.emit(TextBlock{n.paint.textValue, n.paint, n.paint.textColor, 0.5f, 0.0f, 0.0f, 100.0f, nullptr, true},
                     out);

        REQUIRE(out.texts().size() == 2);
        const TextInstance &silhouette = out.texts()[0];
        CHECK(silhouette.paint == kGlyphPaintColorSilhouette);
        CHECK(silhouette.b == doctest::Approx(0.0f));
        CHECK(silhouette.a > 0.0f);
        const TextInstance &emoji = out.texts()[1];
        CHECK(emoji.paint == kGlyphPaintColorImage);
        CHECK(emoji.r == doctest::Approx(0.5f));
        CHECK(emoji.g == doctest::Approx(0.5f));
        CHECK(emoji.b == doctest::Approx(0.5f));
        CHECK(emoji.a == doctest::Approx(0.5f));
    }
}
