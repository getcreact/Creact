#ifndef CREACT_TESTS_UNIT_TEXT_INPUT_DRAW_FIXTURES_H
#define CREACT_TESTS_UNIT_TEXT_INPUT_DRAW_FIXTURES_H

#include "text_draw_fixtures.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace creact::test {
    class InkedHalfEm final : public GlyphSource {
    public:
        void *findFont(const std::string &, int) override { return nullptr; }

        creact::Glyph glyph(void *, float size, int, uint32_t, int) override {
            creact::Glyph g;
            g.valid = true;
            g.w = 4;
            g.h = 4;
            g.bearingY = -4;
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

    inline creact::PrimitiveNode inputField(const std::string &value, float w = 200.0f, float h = 30.0f) {
        creact::PrimitiveNode n;
        n.type = creact::PrimitiveType::TextInput;
        n.layout.x = 10;
        n.layout.w = w;
        n.layout.h = h;
        n.paint.textValue = value;
        n.paint.fontSize = 16;
        n.paint.textColor = {1, 1, 1, 1};
        n.editInput().edit.focused = true;

        return n;
    }

    inline creact::DrawList buildInput(creact::PrimitiveNode &n) {
        InkedHalfEm glyphs;
        creact::DrawList list;
        list.build(&n, nullResolver, &glyphs, 1.0f);

        return list;
    }

    inline size_t clipCount(const creact::DrawList &list) {
        size_t n = 0;
        for (const creact::DrawCmd &c: list.commands()) {
            if (c.kind == creact::DrawKind::BeginClip) ++n;
        }

        return n;
    }
}

#endif
