#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_FAMILY_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_FAMILY_H

#include "render/font_weight.h"

#include <string>
#include <string_view>
#include <vector>

namespace creact {
    std::vector<std::string> parseFontFamilyList(std::string_view css);

    struct FontStem {
        std::string family;
        int weight = kFontWeightNormal;
        bool italic = false;
    };

    FontStem parseFontStem(std::string_view stem);
}

#endif
