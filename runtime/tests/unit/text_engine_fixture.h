#ifndef CREACT_TESTS_UNIT_TEXT_ENGINE_FIXTURE_H
#define CREACT_TESTS_UNIT_TEXT_ENGINE_FIXTURE_H

#include "layout/text_layout.h"
#include "render/measure_glyph_source.h"
#include "render/text_style.h"

#include <cstdint>
#include <string>

namespace creact::test {
    inline bool isAsciiLetter(uint32_t cp) {
        return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z');
    }

    class KerningGlyphs final : public creact::MeasureGlyphSource {
    public:
        void *handle = nullptr;

        creact::GlyphMetrics glyphMetrics(void *, float size, int, uint32_t) override {
            creact::GlyphMetrics g;
            g.valid = true;
            g.advance = size * 0.5f;

            return g;
        }

        creact::LineMetrics lineMetrics(void *, float size) override {
            creact::LineMetrics m;
            m.ascent = size * 0.8f;
            m.descent = size * 0.2f;
            m.lineGap = size * 0.25f;
            m.xHeight = size * 0.5f;

            return m;
        }

        float kerning(void *, float, uint32_t prev, uint32_t cp) override {
            return isAsciiLetter(prev) && isAsciiLetter(cp) ? -1.0f : 0.0f;
        }

        void *findFont(const std::string &, int) override { return handle; }
    };

    inline creact::TextStyle baseStyle() {
        creact::TextStyle s;
        s.size = 20.0f;

        return s;
    }

    inline creact::TextRunStyle runOf(float size, uint16_t parent = 0) {
        creact::TextRunStyle r;
        r.size = size;
        r.parent = parent;

        return r;
    }

    struct TextEngine {
        KerningGlyphs glyphs;
        creact::TextLayoutCache cache;

        const creact::TextLayoutResult &run(const std::string &text, const creact::TextStyle &style,
                                            float maxWidth = -1.0f) {
            return creact::layoutText(&glyphs, text, style, maxWidth, cache);
        }
    };
}

#endif
