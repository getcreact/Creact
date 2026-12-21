#ifndef CREACT_TESTS_UNIT_TEXT_SPAN_FIXTURE_H
#define CREACT_TESTS_UNIT_TEXT_SPAN_FIXTURE_H

#include "layout_fixture.h"
#include "text_draw_fixtures.h"

#include "layout/text_layout.h"
#include "layout/text_metrics.h"
#include "layout/text_spans.h"

#include <cmath>
#include <initializer_list>
#include <string>

namespace creact::test {
    class SizedGlyphs final : public creact::GlyphSource {
    public:
        void *findFont(const std::string &, int) override { return nullptr; }

        creact::Glyph glyph(void *, float size, int, uint32_t cp, int) override {
            creact::Glyph g;
            g.valid = true;
            g.u1 = 0.5f;
            g.v1 = 0.5f;
            g.w = int(size * 0.5f);
            g.h = int(size * 0.5f);
            g.bearingY = -int(size * 0.8f);
            g.advance = cp == ' ' ? size * 0.25f : size * 0.5f;

            return g;
        }

        creact::LineMetrics lineMetrics(void *, float size) override {
            creact::LineMetrics m;
            m.ascent = size * 0.8f;
            m.descent = size * 0.2f;

            return m;
        }
    };

    struct SpanFixture {
        creact::Layout &layout;
        SizedGlyphs glyphs;

        explicit SpanFixture(creact::Layout &target) : layout(target) { layout.setMeasureGlyphSource(&glyphs); }

        ~SpanFixture() { layout.setMeasureGlyphSource(nullptr); }

        SpanFixture(const SpanFixture &) = delete;

        SpanFixture &operator=(const SpanFixture &) = delete;
    };

    inline void bind(LayoutTree &t, creact::PrimitiveNode *owner) {
        creact::bindTextSpans(owner, [&t](uint32_t h) { return t.byHandle(h); });
    }

    inline std::string runsOf(std::initializer_list<std::initializer_list<long long>> spans) {
        std::string out;
        for (const auto &s: spans) {
            for (long long v: s) {
                if (!out.empty()) out += ",";

                out += std::to_string(v);
            }
        }

        return out;
    }

    inline creact::PrimitiveNode *owner(LayoutTree &t, const std::string &json, const std::string &runs) {
        std::string props = json;
        props.insert(props.size() - 1, std::string(R"(,"textRuns":")") + runs + "\"");
        creact::PrimitiveNode *n = t.add(t.root, props, creact::PrimitiveType::Text);
        bind(t, n);

        return n;
    }

    inline const creact::TextLayoutResult &laidOut(creact::PrimitiveNode *n) {
        const float w = n->layout.w - n->layout.padL - n->layout.padR;

        return creact::layoutNodeText(creact::measureGlyphsOf(*n), *n, w).result;
    }

    inline bool sameColor(const creact::TextInstance &t, float r, float g, float b) {
        return std::fabs(t.r - r) < 1e-3f && std::fabs(t.g - g) < 1e-3f && std::fabs(t.b - b) < 1e-3f;
    }
}

#endif
