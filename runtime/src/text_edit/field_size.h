#ifndef CREACT_TEXT_EDIT_FIELD_SIZE_H
#define CREACT_TEXT_EDIT_FIELD_SIZE_H

#include "layout/text_metrics.h"
#include "render/primitive_node.h"

#include <optional>

namespace creact::text_edit {
    struct FieldSize {
        float width = 0.0f;
        float height = 0.0f;
    };

    int fieldRows(const PrimitiveNode &node);

    std::optional<FieldSize> fieldIntrinsicSize(const PrimitiveNode &node, MeasureGlyphSource *glyphs, float width,
                                                bool widthExact);
}

#endif
