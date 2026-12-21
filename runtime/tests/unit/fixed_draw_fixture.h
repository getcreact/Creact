#ifndef CREACT_TESTS_UNIT_FIXED_DRAW_FIXTURE_H
#define CREACT_TESTS_UNIT_FIXED_DRAW_FIXTURE_H

#include <doctest/doctest.h>

#include "text_draw_fixtures.h"

#include "render/affine.h"
#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/instance_bounds.h"
#include "render/primitive_node.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace creact::test {
    inline void fill(creact::PrimitiveNode *n, float r, float g, float b) {
        n->paint.background = creact::Color{r, g, b, 1.0f};
    }

    inline std::optional<size_t> boxIndex(const creact::DrawList &list, float r, float g, float b) {
        const std::vector<creact::BoxInstance> &boxes = list.boxes();
        for (size_t i = 0; i < boxes.size(); ++i) {
            if (boxes[i].fillR == r && boxes[i].fillG == g && boxes[i].fillB == b) return i;
        }

        return std::nullopt;
    }

    inline creact::AffineBounds boundsOf(const creact::DrawList &list, std::optional<size_t> index) {
        REQUIRE(index);

        return creact::instanceScreenBounds(list.boxes()[*index]);
    }

    inline bool drawsBox(const creact::DrawCmd &c, size_t index) {
        return c.kind == creact::DrawKind::Box && index >= c.instanceFirst && index < c.instanceFirst + c.instanceCount;
    }

    inline std::optional<int> clipDepthAt(const creact::DrawList &list, std::optional<size_t> index) {
        REQUIRE(index);
        int depth = 0;
        for (const creact::DrawCmd &c: list.commands()) {
            if (c.kind == creact::DrawKind::BeginClip) ++depth;
            else if (c.kind == creact::DrawKind::EndClip) --depth;
            else if (drawsBox(c, *index)) return depth;
        }

        return std::nullopt;
    }

    inline std::optional<int> clipDepthAtKind(const creact::DrawList &list, creact::DrawKind kind) {
        int depth = 0;
        for (const creact::DrawCmd &c: list.commands()) {
            if (c.kind == kind) return depth;

            if (c.kind == creact::DrawKind::BeginClip) ++depth;
            else if (c.kind == creact::DrawKind::EndClip) --depth;
        }

        return std::nullopt;
    }

    inline creact::DrawList drawnFrame(creact::PrimitiveNode *root) {
        creact::DrawList list;
        list.setViewport(400.0f, 300.0f);
        list.build(root, nullResolver, nullptr, 1.0f);

        return list;
    }
}

#endif
