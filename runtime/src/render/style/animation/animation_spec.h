#ifndef CREACT_RENDER_STYLE_ANIMATION_ANIMATION_SPEC_H
#define CREACT_RENDER_STYLE_ANIMATION_ANIMATION_SPEC_H

#include "render/style/animation/easing.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    enum class FillMode : uint8_t {
        None,
        Forwards,
        Backwards,
        Both,
    };

    enum class PlaybackDirection : uint8_t {
        Normal,
        Reverse,
        Alternate,
        AlternateReverse,
    };

    struct AnimationSpec {
        std::string name;
        double durationMs = 0;
        double delayMs = 0;
        Easing easing;
        double iterations = 1;
        bool infinite = false;
        PlaybackDirection direction = PlaybackDirection::Normal;
        FillMode fillMode = FillMode::None;
        bool paused = false;

        bool isNone() const;
    };

    inline bool fillsForwards(FillMode m) {
        return m == FillMode::Forwards || m == FillMode::Both;
    }

    inline bool fillsBackwards(FillMode m) {
        return m == FillMode::Backwards || m == FillMode::Both;
    }

    struct AnimationLonghands {
        std::string name;
        std::string duration;
        std::string timingFunction;
        std::string delay;
        std::string iterationCount;
        std::string direction;
        std::string fillMode;
        std::string playState;
    };

    std::optional<AnimationSpec> parseAnimationSpec(std::string_view s);

    std::vector<AnimationSpec> composeAnimationSpecs(std::string_view shorthand, const AnimationLonghands &longhands);
}

#endif
