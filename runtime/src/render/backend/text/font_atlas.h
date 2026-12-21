#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_ATLAS_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_ATLAS_H

#include "creact/assets.hpp"
#include "render/backend/text/font_library.h"
#include "render/backend/text/glyph_atlas_store.h"
#include "render/backend/text/glyph_packer.h"
#include "render/backend/text/glyph_source.h"

#include <cstdint>
#include <mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace creact {
    struct AtlasUpload {
        AtlasPageKind kind = AtlasPageKind::Alpha;
        const uint8_t *pixels = nullptr;
        AtlasPage page;
        const std::vector<AtlasRect> *rects = nullptr;
    };

    class FontAtlas : public GlyphSource {
    public:
        FontAtlas();

        ~FontAtlas() override;

        bool loadFonts(IAssetSource &source);

        bool loadFonts(const std::string &assetsRoot);

        bool loadFont(IAssetSource &source, const std::string &path, const std::string &name);

        void unloadFonts();

        void setSystemFontFamilies(const SystemFontFamilies &families);

        bool hasFonts() const;

        bool wantsRetryFrame() const;

        void flush();

        void *findFont(const std::string &family, int weight) override;

        void *findFontStyled(const std::string &family, int weight, FontSlant slant) override;

        Glyph glyph(void *font, float size, int weight, uint32_t cp, int subpixelPhase) override;

        void glyphLayers(void *font, float size, int weight, uint32_t cp, int subpixelPhase,
                         std::vector<GlyphLayer> &out) override;

        GlyphMetrics glyphMetrics(void *font, float size, int weight, uint32_t cp) override;

        LineMetrics lineMetrics(void *font, float size) override;

        float kerning(void *font, float size, uint32_t prevCp, uint32_t currCp) override;

        void glyphAdvances(void *font, float size, int weight, std::span<const uint32_t> cps,
                           std::span<GlyphAdvance> out) override;

        void beginFrame() override;

        const GlyphAtlasStore &store() const { return alpha_.store; }

        const GlyphAtlasStore &colorStore() const { return color_.store; }

        std::string primaryFaceName(void *font);

        std::string glyphFaceName(void *font, uint32_t cp);

        bool synthesizesOblique(void *font, uint32_t cp);

    protected:
        virtual bool ensureAtlasStorage([[maybe_unused]] AtlasPageKind kind, [[maybe_unused]] const AtlasPage &page) {
            return true;
        }

        virtual bool uploadAtlas([[maybe_unused]] const AtlasUpload &upload) { return true; }

        virtual void releasePageStorage([[maybe_unused]] AtlasPageKind kind) {}

        void dropGpuStorage();

    private:
        struct Page {
            GlyphAtlasStore store;
            int storageSize = 0;
        };

        FontStack *stackOrDefault(void *font);

        void flushPage(AtlasPageKind kind, Page &page);

        bool ensurePageStorage(AtlasPageKind kind, Page &page);

        void releaseStorage(AtlasPageKind kind, Page &page);

        void releaseAllStorage();

        GlyphMetrics cachedMetrics(const GlyphKey &key);

        mutable std::mutex mu_;
        FontLibrary fonts_;
        Page alpha_{GlyphAtlasStore(kAlphaPage)};
        Page color_{GlyphAtlasStore(kColorPage)};
        GlyphPacker packer_{alpha_.store, color_.store};
        std::unordered_map<GlyphKey, GlyphMetrics, GlyphKeyHash> metrics_;
    };
}

#endif
