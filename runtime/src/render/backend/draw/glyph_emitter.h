#ifndef CREACT_RENDER_BACKEND_DRAW_GLYPH_EMITTER_H
#define CREACT_RENDER_BACKEND_DRAW_GLYPH_EMITTER_H

#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/draw_instances.h"
#include "render/backend/text/glyph_source.h"
#include "render/style/color.h"

#include <cstdint>
#include <vector>

namespace creact {
    struct GlyphFont {
        void *face = nullptr;
        float size = 0.0f;
        float deviceSize = 0.0f;
        int weight = 0;
    };

    struct GlyphInk {
        Color color;
        float opacity = 1.0f;
        bool shadow = false;
    };

    float snapToPixel(float v, float scale);

    class GlyphEmitter {
    public:
        void begin(GlyphSource *glyphs, float scale, float scaleY);

        void emit(const GlyphFont &font, uint32_t cp, float pen, float baseline, const GlyphInk &ink, DrawBuffers &out);

    private:
        void emitColorLayers(const GlyphFont &font, uint32_t cp, float originDevice, int phase, float baseline,
                             const GlyphInk &ink, DrawBuffers &out);

        void emitColorImage(const Glyph &g, float originDevice, float baseline, const GlyphInk &ink, DrawBuffers &out);

        TextInstance glyphInstance(const Glyph &g, float originDevice, float baseline, const Color &color,
                                   float paint) const;

        GlyphSource *glyphs_ = nullptr;
        std::vector<GlyphLayer> layers_;
        float scale_ = 1.0f;
        float scaleY_ = 1.0f;
    };
}

#endif
