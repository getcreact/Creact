#ifndef CREACT_TESTS_UNIT_RECORDING_ATLAS_H
#define CREACT_TESTS_UNIT_RECORDING_ATLAS_H

#include <doctest/doctest.h>

#include "font_fixtures.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    class RecordingAtlas final : public creact::FontAtlas {
    public:
        int storageCalls = 0;
        int colorStorageCalls = 0;
        int uploadCalls = 0;
        int colorUploadCalls = 0;
        int releaseCalls = 0;
        int64_t uploadedPixels = 0;
        int lastStorageSize = 0;
        creact::AtlasPage lastUploadPage;
        std::vector<creact::AtlasRect> lastUploadRects;
        bool storageFails = false;

    protected:
        bool ensureAtlasStorage(creact::AtlasPageKind kind, const creact::AtlasPage &page) override {
            ++storageCalls;
            if (kind == creact::AtlasPageKind::Color) ++colorStorageCalls;

            lastStorageSize = page.size;

            return !storageFails;
        }

        bool uploadAtlas(const creact::AtlasUpload &upload) override {
            ++uploadCalls;
            if (upload.kind == creact::AtlasPageKind::Color) ++colorUploadCalls;
            for (const creact::AtlasRect &rect: *upload.rects) uploadedPixels += int64_t(rect.w) * rect.h;
            CHECK(upload.pixels != nullptr);
            lastUploadPage = upload.page;
            lastUploadRects = *upload.rects;

            return true;
        }

        void releasePageStorage([[maybe_unused]] creact::AtlasPageKind kind) override { ++releaseCalls; }
    };

    inline bool withFonts(RecordingAtlas &atlas) {
        atlas.loadFonts("");

        return atlas.hasFonts();
    }

    inline creact::Glyph glyphOf(creact::FontAtlas &atlas, const std::string &family, float size, int weight,
                                 uint32_t cp, int phase = 0) {
        return atlas.glyph(atlas.findFont(family, weight), size, weight, cp, phase);
    }

    inline bool overflowWithLargeGlyphs(creact::FontAtlas &atlas) {
        for (int size = 200; size <= 400; size += 4) {
            for (uint32_t cp = U'A'; cp <= U'Z'; ++cp) {
                if (!glyphOf(atlas, "", float(size), 400, cp).hasInk()) return true;
            }
        }

        return false;
    }

    inline bool loadThreeNamedFonts(FontMemoryAssets &source) {
        std::vector<uint8_t> bytes;
        if (!wideFontBytes(bytes)) return false;

        for (const char *name: {"Default-Regular", "Alpha-Regular", "Beta-Regular"}) source.putFont(name, bytes);

        return true;
    }

    inline const uint8_t *centerPixelOf(const creact::GlyphAtlasStore &store, const creact::Glyph &g) {
        const int x = int((g.u0 + g.u1) * 0.5f * float(store.page().size));
        const int y = int((g.v0 + g.v1) * 0.5f * float(store.page().size));

        return store.pixels() + size_t(y) * size_t(store.stride()) + size_t(x) * 4;
    }
}

#endif
