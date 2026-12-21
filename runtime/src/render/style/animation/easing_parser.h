#ifndef CREACT_RENDER_STYLE_ANIMATION_EASING_PARSER_H
#define CREACT_RENDER_STYLE_ANIMATION_EASING_PARSER_H

#include "render/style/animation/easing.h"

#include <optional>
#include <string_view>

namespace creact {
    std::optional<Easing> parseEasing(std::string_view s);

    bool looksLikeEasing(std::string_view s);

    Easing easingOrEase(std::string_view s, std::string_view warningPrefix);
}

#endif
