#ifndef CREACT_TESTS_UNIT_LAYER_DRAW_FIXTURE_H
#define CREACT_TESTS_UNIT_LAYER_DRAW_FIXTURE_H

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_target.h"
#include "render/primitive_node.h"

#include <string>

namespace creact::test {
    inline creact::DrawList buildLayeredList(creact::PrimitiveNode *root,
                                             creact::DrawFeatures features = creact::DrawFeatures{}) {
        creact::DrawList list;
        list.setFeatures(features);
        list.setViewport(400.0f, 300.0f);
        static int texture = 0;
        list.build(root, [](std::string_view) -> void * { return &texture; }, nullptr, 1.0f);

        return list;
    }
}

#endif
