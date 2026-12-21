#ifndef CREACT_TESTS_UNIT_COMPOSITING_FIXTURES_H
#define CREACT_TESTS_UNIT_COMPOSITING_FIXTURES_H

#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/affine.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/instance_bounds.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"
#include "render/style/transform_parser.h"

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace creact::test {
    class InkedGlyphs final : public creact::GlyphSource {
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

    struct NodeTree {
        std::vector<std::unique_ptr<creact::PrimitiveNode>> nodes;

        creact::PrimitiveNode *make(creact::PrimitiveType type, float x, float y, float w, float h,
                                    creact::PrimitiveNode *parent = nullptr) {
            nodes.push_back(std::make_unique<creact::PrimitiveNode>());
            creact::PrimitiveNode *n = nodes.back().get();
            n->type = type;
            n->layout = creact::PrimitiveNode::Layout{};
            n->layout.x = x;
            n->layout.y = y;
            n->layout.w = w;
            n->layout.h = h;
            if (parent) {
                n->parent = parent;
                parent->children.push_back(n);
            }

            return n;
        }

        creact::PrimitiveNode *box(float x, float y, float w, float h, creact::PrimitiveNode *parent = nullptr,
                                   creact::Color c = creact::Color{1.0f, 0.0f, 0.0f, 1.0f}) {
            creact::PrimitiveNode *n = make(creact::PrimitiveType::Box, x, y, w, h, parent);
            n->paint.background = c;

            return n;
        }
    };

    inline void setCssTransform(creact::PrimitiveNode *n, const char *css) {
        const std::optional<creact::TransformMatrix2x3> parsedTransform = creact::parseTransform(css);
        REQUIRE(parsedTransform);
        n->paint.transform = *parsedTransform;
    }

    inline creact::Point2D screenPoint(const creact::BoxInstance &inst, float x, float y) {
        return creact::instanceTransform(inst).apply(x, y);
    }

    inline size_t countKind(std::span<const creact::DrawCmd> commands, creact::DrawKind kind) {
        size_t n = 0;
        for (const creact::DrawCmd &c: commands) n += c.kind == kind ? 1 : 0;

        return n;
    }

    inline size_t countKind(const creact::DrawList &list, creact::DrawKind kind) {
        return countKind(list.commands(), kind);
    }

    inline const creact::DrawCmd *firstOfKind(const creact::DrawList &list, creact::DrawKind kind) {
        for (const creact::DrawCmd &c: list.commands()) {
            if (c.kind == kind) return &c;
        }

        return nullptr;
    }

    inline float approxPx(float v) {
        return std::round(v * 1000.0f) / 1000.0f;
    }
}

#endif
