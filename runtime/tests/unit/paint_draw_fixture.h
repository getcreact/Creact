#ifndef CREACT_TESTS_UNIT_PAINT_DRAW_FIXTURE_H
#define CREACT_TESTS_UNIT_PAINT_DRAW_FIXTURE_H

#include "paint_key_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"

#include <string>

namespace creact::test {
    inline constexpr float kOuterShadowMode = 10.0f;
    inline constexpr float kInsetShadowMode = 11.0f;
    inline constexpr float kStyledBorderMode = 12.0f;

    struct PaintDrawFixture : PaintKeyFixture {
        creact::PrimitiveNode *box(const std::string &json, creact::PrimitiveNode *parent = nullptr) {
            return add(parent ? parent : root, json);
        }

        creact::DrawList draw(creact::DrawFeatures features = creact::DrawFeatures{}) {
            static int texture = 0;
            creact::DrawList list;
            list.setFeatures(features);
            list.setViewport(400.0f, 300.0f);
            list.build(root, [](std::string_view) -> void * { return &texture; }, nullptr, 1.0f);

            return list;
        }
    };

    inline const creact::BoxInstance *boxWithMode(const creact::DrawList &list, float mode) {
        for (const creact::BoxInstance &b: list.boxes()) {
            if (b.gradMode == mode) return &b;
        }

        return nullptr;
    }
}

#endif
