#ifndef CREACT_RENDER_BACKEND_TEXT_COLR_TABLES_H
#define CREACT_RENDER_BACKEND_TEXT_COLR_TABLES_H

#include "render/backend/text/font_table_view.h"
#include "render/style/color.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    struct ClipBox {
        float xMin = 0.0f;
        float yMin = 0.0f;
        float xMax = 0.0f;
        float yMax = 0.0f;
    };

    struct ColrTables {
        FontTableView colr;
        std::vector<Color> palette;
        size_t baseGlyphList = 0;
        size_t layerList = 0;
        size_t clipList = 0;

        static ColrTables parse(std::span<const uint8_t> font, int faceIndex);

        bool empty() const { return baseGlyphList == 0; }

        std::optional<size_t> basePaint(int glyph) const;

        std::optional<size_t> layerPaint(uint32_t index) const;

        std::optional<ClipBox> clipBox(int glyph) const;
    };
}

#endif
