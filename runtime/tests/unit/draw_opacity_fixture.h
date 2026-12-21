#ifndef CREACT_TESTS_UNIT_DRAW_OPACITY_FIXTURE_H
#define CREACT_TESTS_UNIT_DRAW_OPACITY_FIXTURE_H

#include <doctest/doctest.h>

#include "render/backend/draw/draw_list.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"

#include <memory>
#include <string>
#include <vector>

namespace creact::test {
    constexpr creact::Color kGreen{0.2f, 0.8f, 0.4f, 1.0f};

    struct OpacityTree {
        std::vector<std::unique_ptr<creact::PrimitiveNode>> nodes;

        creact::PrimitiveNode *make(creact::PrimitiveType type, float opacity,
                                    creact::PrimitiveNode *parent = nullptr) {
            nodes.push_back(std::make_unique<creact::PrimitiveNode>());
            creact::PrimitiveNode *n = nodes.back().get();
            n->type = type;
            n->layout.w = 100;
            n->layout.h = 40;
            n->paint.opacity = opacity;
            if (parent) {
                n->parent = parent;
                parent->children.push_back(n);
            }

            return n;
        }

        creact::PrimitiveNode *box(float opacity, creact::Color background, creact::PrimitiveNode *parent = nullptr) {
            creact::PrimitiveNode *n = make(creact::PrimitiveType::Box, opacity, parent);
            n->paint.background = background;

            return n;
        }
    };

    inline void checkPremultiplied(const float *rgba, const creact::Color &c, float alpha) {
        CHECK(rgba[0] == doctest::Approx(c.r * alpha));
        CHECK(rgba[1] == doctest::Approx(c.g * alpha));
        CHECK(rgba[2] == doctest::Approx(c.b * alpha));
        CHECK(rgba[3] == doctest::Approx(alpha));
    }

    inline void checkFill(const creact::BoxInstance &b, const creact::Color &c, float alpha) {
        const float rgba[4] = {b.fillR, b.fillG, b.fillB, b.fillA};
        checkPremultiplied(rgba, c, alpha);
    }

    inline void checkBorder(const creact::BoxInstance &b, const creact::Color &c, float alpha) {
        const float rgba[4] = {b.bordR, b.bordG, b.bordB, b.bordA};
        checkPremultiplied(rgba, c, alpha);
    }

    template<typename Instance>
    void checkTint(const Instance &i, const creact::Color &c, float alpha) {
        const float rgba[4] = {i.r, i.g, i.b, i.a};
        checkPremultiplied(rgba, c, alpha);
    }

    inline creact::DrawList drawnWithOpacity(creact::PrimitiveNode *root, creact::GlyphSource *glyphs = nullptr) {
        creact::DrawList list;
        static int token = 0;
        list.build(root, [](std::string_view) -> void * { return &token; }, glyphs, 1.0f);

        return list;
    }
}

#endif
