#ifndef CREACT_TESTS_UNIT_TEXT_LAYOUT_FIXTURE_H
#define CREACT_TESTS_UNIT_TEXT_LAYOUT_FIXTURE_H

#include "layout/text_layout.h"
#include "render/measure_glyph_source.h"
#include "render/text_style.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    class MonoGlyphs final : public creact::MeasureGlyphSource {
    public:
        creact::GlyphMetrics glyphMetrics(void *, float, int, uint32_t cp) override {
            creact::GlyphMetrics g;
            g.valid = true;
            g.advance = cp == ' ' ? 5.0f : cp == '-' ? 4.0f : cp == 0x2026 ? 6.0f : 10.0f;

            return g;
        }

        creact::LineMetrics lineMetrics(void *, float size) override {
            creact::LineMetrics m;
            m.ascent = size * 0.8f;
            m.descent = size * 0.2f;
            m.lineGap = size * 0.25f;

            return m;
        }
    };

    struct TextLayoutProbe {
        MonoGlyphs glyphs;
        creact::TextLayoutCache cache;
        creact::TextStyle style;

        const creact::TextLayoutResult &run(const std::string &text, float width) {
            return creact::layoutText(&glyphs, text, style, width, cache);
        }

        std::vector<std::string> lines(const std::string &text, float width) {
            const creact::TextLayoutResult &r = run(text, width);
            std::vector<std::string> out;
            for (const creact::TextLine &l: r.lines) {
                const size_t b = l.first < r.chars.size() ? r.chars[l.first].byte : r.display.size();
                const size_t e = l.contentEnd < r.chars.size() ? r.chars[l.contentEnd].byte : r.display.size();
                out.push_back(r.display.substr(b, e - b));
            }

            return out;
        }
    };

    using Lines = std::vector<std::string>;
}

#endif
