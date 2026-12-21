#ifndef CREACT_LAYOUT_PAINT_PAINT_KEYS_H
#define CREACT_LAYOUT_PAINT_PAINT_KEYS_H

#include "layout/paint/paint_key.h"
#include "render/primitive_node.h"

#include <string_view>

namespace creact {
    void applyPaintKey(PrimitiveNode *node, PaintKey key, const PropValue &v);

    void applyPaintKey(PrimitiveNode *node, std::string_view key, const PropValue &v);
}

#endif
