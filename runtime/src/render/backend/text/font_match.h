#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_MATCH_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_MATCH_H

#include "render/backend/text/font_tables.h"
#include "render/font_weight.h"

#include <cstddef>
#include <span>

namespace creact {
    struct FaceDescriptor {
        int weightMin = kFontWeightNormal;
        int weightMax = kFontWeightNormal;
        FontSlant style = FontSlant::Normal;

        bool operator==(const FaceDescriptor &o) const = default;
    };

    inline FaceDescriptor describeFace(const FontTableInfo &tables) {
        const int weight = tables.nominalWeight();

        return FaceDescriptor{weight, weight, tables.slant()};
    }

    size_t matchFontDescriptor(std::span<const FaceDescriptor> descriptors, int weight, FontSlant slant);
}

#endif
