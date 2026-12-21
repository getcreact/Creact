#include "render/backend/draw/glyph_emitter.h"

#include "render/backend/draw/opacity.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        struct SubpixelOrigin {
            float originDevice;
            int phase;
        };

        SubpixelOrigin splitSubpixel(float xDevice) {
            const float base = std::floor(xDevice);
            const int phase = int((xDevice - base) * float(kSubpixelPhases) + 0.5f);
            if (phase >= kSubpixelPhases) return SubpixelOrigin{base + 1.0f, 0};

            return SubpixelOrigin{base, std::max(phase, 0)};
        }

        Color opacityTint(float opacity) {
            return Color{opacity, opacity, opacity, opacity};
        }

        Color layerColor(const GlyphLayer &layer, const GlyphInk &ink) {
            if (ink.shadow || !layer.color) return ink.color;

            return premultiplied(*layer.color, ink.opacity);
        }
    }

    float snapToPixel(float v, float scale) {
        return std::floor(v * scale + 0.5f) / scale;
    }

    void GlyphEmitter::begin(GlyphSource *glyphs, float scale, float scaleY) {
        glyphs_ = glyphs;
        scale_ = scale;
        scaleY_ = scaleY;
    }

    void GlyphEmitter::emit(const GlyphFont &font, uint32_t cp, float pen, float baseline, const GlyphInk &ink,
                            DrawBuffers &out) {
        const SubpixelOrigin origin = splitSubpixel(pen * scale_);
        const Glyph g = glyphs_->glyph(font.face, font.deviceSize, font.weight, cp, origin.phase);
        if (g.layered) {
            emitColorLayers(font, cp, origin.originDevice, origin.phase, baseline, ink, out);

            return;
        }

        if (!g.valid || !g.hasInk()) return;

        if (g.color) emitColorImage(g, std::round(pen * scale_), baseline, ink, out);
        else out.addText(glyphInstance(g, origin.originDevice, baseline, ink.color, kGlyphPaintCoverage));
    }

    void GlyphEmitter::emitColorImage(const Glyph &g, float originDevice, float baseline, const GlyphInk &ink,
                                      DrawBuffers &out) {
        if (ink.shadow) {
            out.addText(glyphInstance(g, originDevice, baseline, ink.color, kGlyphPaintColorSilhouette));

            return;
        }

        out.addText(glyphInstance(g, originDevice, baseline, opacityTint(ink.opacity), kGlyphPaintColorImage));
    }

    void GlyphEmitter::emitColorLayers(const GlyphFont &font, uint32_t cp, float originDevice, int phase,
                                       float baseline, const GlyphInk &ink, DrawBuffers &out) {
        glyphs_->glyphLayers(font.face, font.deviceSize, font.weight, cp, phase, layers_);
        for (const GlyphLayer &layer: layers_) {
            if (!layer.glyph.valid || !layer.glyph.hasInk()) continue;

            out.addText(
                glyphInstance(layer.glyph, originDevice, baseline, layerColor(layer, ink), kGlyphPaintCoverage));
        }
    }

    TextInstance GlyphEmitter::glyphInstance(const Glyph &g, float originDevice, float baseline, const Color &color,
                                             float paint) const {
        TextInstance t{};
        t.x = (originDevice + float(g.bearingX)) / scale_;
        t.y = snapToPixel(baseline + float(g.bearingY) / scale_, scaleY_);
        t.w = float(g.w) / scale_;
        t.h = float(g.h) / scaleY_;
        t.uvX = g.u0;
        t.uvY = g.v0;
        t.uvW = g.u1 - g.u0;
        t.uvH = g.v1 - g.v0;
        t.r = color.r;
        t.g = color.g;
        t.b = color.b;
        t.a = color.a;
        t.paint = paint;

        return t;
    }
}
