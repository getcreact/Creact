#ifndef CREACT_RENDER_STYLE_ANIMATION_ANIMATION_KEYWORDS_H
#define CREACT_RENDER_STYLE_ANIMATION_ANIMATION_KEYWORDS_H

#include "render/style/animation/animation_spec.h"

#include <optional>
#include <string_view>

namespace creact {
    struct IterationCount {
        double count = 1;
        bool infinite = false;
    };

    std::optional<FillMode> parseFillMode(std::string_view s);

    std::optional<PlaybackDirection> parsePlaybackDirection(std::string_view s);

    std::optional<bool> parsePaused(std::string_view s);

    std::optional<IterationCount> parseIterationCount(std::string_view s);

    void applyIterationCount(AnimationSpec &spec, const IterationCount &count);
}

#endif
