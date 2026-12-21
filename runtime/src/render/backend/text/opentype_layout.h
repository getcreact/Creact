#ifndef CREACT_RENDER_BACKEND_TEXT_OPENTYPE_LAYOUT_H
#define CREACT_RENDER_BACKEND_TEXT_OPENTYPE_LAYOUT_H

#include "render/backend/text/font_table_view.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace creact {
    std::optional<size_t> coverageIndex(FontTableView coverage, int glyph);

    uint16_t glyphClass(FontTableView classDef, int glyph);
}

#endif
