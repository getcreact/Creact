#ifndef CREACT_RENDER_SVG_SVG_CURRENT_COLOR_H
#define CREACT_RENDER_SVG_SVG_CURRENT_COLOR_H

#include "render/style/color.h"

#include <string>
#include <string_view>

namespace creact {
    bool usesCurrentColor(std::string_view markup);

    std::string withCurrentColor(std::string_view markup, const Color &color);
}

#endif
