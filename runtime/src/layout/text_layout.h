#ifndef CREACT_LAYOUT_TEXT_LAYOUT_H
#define CREACT_LAYOUT_TEXT_LAYOUT_H

#include "render/measure_glyph_source.h"
#include "render/primitive_node.h"
#include "render/text_layout_cache.h"

#include <string>

namespace creact {
    const TextLayoutResult &layoutText(MeasureGlyphSource *glyphs, const std::string &text, const TextStyle &style,
                                       float maxWidth, TextLayoutCache &cache);

    const TextLayoutCache &layoutNodeText(MeasureGlyphSource *glyphs, const PrimitiveNode &n, float maxWidth);
}

#endif
