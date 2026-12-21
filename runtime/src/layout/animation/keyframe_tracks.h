#ifndef CREACT_LAYOUT_ANIMATION_KEYFRAME_TRACKS_H
#define CREACT_LAYOUT_ANIMATION_KEYFRAME_TRACKS_H

#include "render/style/animator.h"

#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct KeyframeTrackPoint {
        float offset = 0;
        AnimatedValue value;
        PropValue raw;
        std::optional<Easing> easing;
    };

    struct KeyframeTrack {
        std::string key;
        std::optional<AnimatableProp> prop;
        bool hasStart = false;
        bool hasEnd = false;
        std::vector<KeyframeTrackPoint> points;
    };

    struct KeyframeTracks {
        std::vector<KeyframeTrack> tracks;
    };

    const KeyframeTracks &keyframeTracksOf(const Keyframes &kf, const PrimitiveNode &node);

    AnimatablePropSet keyframePropsOf(const KeyframeTracks &tracks);

    AnimatedValue animatedValueFromStyle(AnimatableProp prop, const std::string &key, const PropValue &value,
                                         const PrimitiveNode &node);
}

#endif
