#ifndef CREACT_TESTS_UNIT_TEXT_DRAW_FIXTURES_H
#define CREACT_TESTS_UNIT_TEXT_DRAW_FIXTURES_H

#include "render/backend/draw/draw_list.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    class FixedGlyphSource : public creact::GlyphSource {
    public:
        void *findFont(const std::string &, int) override { return nullptr; }

        creact::Glyph glyph(void *, float, int, uint32_t, int) override {
            creact::Glyph g;
            g.valid = true;
            g.u0 = 0.0f;
            g.v0 = 0.0f;
            g.u1 = 0.5f;
            g.v1 = 0.5f;
            g.w = 8;
            g.h = 8;
            g.bearingX = 0;
            g.bearingY = -8;
            g.advance = 8.0f;

            return g;
        }

        creact::LineMetrics lineMetrics(void *, float) override {
            creact::LineMetrics m;
            m.ascent = 8.0f;
            m.descent = 2.0f;
            m.lineGap = 0.0f;

            return m;
        }
    };

    class HalfEmGlyphs final : public creact::GlyphSource {
    public:
        void *findFont(const std::string &, int) override { return nullptr; }

        creact::Glyph glyph(void *, float size, int, uint32_t, int) override {
            creact::Glyph g;
            g.valid = true;
            g.advance = size * 0.5f;

            return g;
        }

        creact::LineMetrics lineMetrics(void *, float size) override {
            creact::LineMetrics m;
            m.ascent = size * 0.8f;
            m.descent = size * 0.2f;

            return m;
        }
    };

    inline creact::PrimitiveNode makeTextNode(const std::string &text) {
        creact::PrimitiveNode n;
        n.type = creact::PrimitiveType::Text;
        n.layout.x = 0;
        n.layout.y = 0;
        n.layout.w = 100;
        n.layout.h = 20;
        n.paint.textValue = text;
        n.paint.fontSize = 16;
        n.paint.textColor = {1, 1, 1, 1};
        n.paint.opacity = 1;

        return n;
    }

    inline const creact::DrawList::TextureResolver nullResolver = [](std::string_view) -> void * { return nullptr; };

    struct Box {
        float x0, y0, x1, y1;
    };

    inline Box instanceBounds(const creact::DrawList &list, const creact::DrawCmd &cmd) {
        Box b{0, 0, 0, 0};
        bool any = false;
        const auto &insts = list.texts();
        for (size_t i = cmd.instanceFirst; i < cmd.instanceFirst + cmd.instanceCount; ++i) {
            const creact::TextInstance &t = insts[i];
            if (t.w <= 0.0f || t.h <= 0.0f) continue;

            if (!any) {
                b.x0 = t.x;
                b.y0 = t.y;
                b.x1 = t.x + t.w;
                b.y1 = t.y + t.h;
                any = true;
                continue;
            }

            b.x0 = std::min(b.x0, t.x);
            b.y0 = std::min(b.y0, t.y);
            b.x1 = std::max(b.x1, t.x + t.w);
            b.y1 = std::max(b.y1, t.y + t.h);
        }

        return b;
    }

    inline std::vector<size_t> kindIndices(const creact::DrawList &list, creact::DrawKind kind) {
        std::vector<size_t> out;
        const auto &cmds = list.commands();
        for (size_t i = 0; i < cmds.size(); ++i) {
            if (cmds[i].kind == kind) out.push_back(i);
        }

        return out;
    }
}

#endif
