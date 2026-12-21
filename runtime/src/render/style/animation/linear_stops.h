#ifndef CREACT_RENDER_STYLE_ANIMATION_LINEAR_STOPS_H
#define CREACT_RENDER_STYLE_ANIMATION_LINEAR_STOPS_H

#include "render/style/animation/easing.h"

#include <optional>
#include <vector>

namespace creact {
    struct CssScanner;

    std::optional<std::vector<LinearStop>> parseLinearStops(CssScanner &c);
}

#endif
