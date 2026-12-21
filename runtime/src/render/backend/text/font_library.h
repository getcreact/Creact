#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_LIBRARY_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_LIBRARY_H

#include "creact/assets.hpp"
#include "render/backend/text/font_catalog.h"
#include "render/backend/text/font_line_metrics.h"
#include "render/backend/text/font_resolver.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/system_fonts.h"
#include "render/font_weight.h"

#include <cstdint>
#include <string>

namespace creact {
    class FontLibrary {
    public:
        FontLibrary() = default;

        FontLibrary(const FontLibrary &) = delete;

        FontLibrary &operator=(const FontLibrary &) = delete;

        bool load(IAssetSource &source, const std::string &path, const std::string &name) {
            const bool loaded = catalog_.load(source, path, name);
            resolver_.invalidate();

            return loaded;
        }

        void loadAssetFonts(IAssetSource &source) {
            catalog_.loadAssetFonts(source);
            resolver_.invalidate();
        }

        void clear() {
            catalog_.clear();
            resolver_.clear();
        }

        void setSystemFamilies(const SystemFontFamilies &families) { resolver_.setSystemFamilies(families); }

        bool empty() const { return catalog_.empty(); }

        FontStack *stack(const std::string &family, int weight, FontSlant slant) {
            return resolver_.stack(family, weight, slant);
        }

        FontStack *defaultStack() { return stack(std::string(), kFontWeightNormal, FontSlant::Normal); }

        GlyphHit glyphFor(FontStack *stack, uint32_t cp) { return resolver_.glyphFor(stack, cp); }

        static bool synthesizesOblique(const FontStack *stack, const FontFace *face) {
            return stack && face && stack->slant != FontSlant::Normal && !face->slanted();
        }

        static LineMetrics lineMetrics(const FontFace *face, float size) { return fontLineMetrics(face, size); }

        float kerning(FontStack *stack, float size, uint32_t prevCp, uint32_t currCp) {
            return resolver_.kerning(stack, size, prevCp, currCp);
        }

        float kerning(const GlyphHit &prev, const GlyphHit &curr, float size) {
            return resolver_.kerning(prev, curr, size);
        }

    private:
        FontCatalog catalog_;
        FontResolver resolver_{catalog_};
    };
}

#endif
