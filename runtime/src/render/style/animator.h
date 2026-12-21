#ifndef CREACT_RENDER_STYLE_ANIMATOR_H
#define CREACT_RENDER_STYLE_ANIMATOR_H

#include "render/primitive_node.h"
#include "render/style/animation/animation_spec.h"
#include "render/style/animation/easing.h"
#include "render/style/animation/keyframes.h"
#include "render/style/animation/transition_spec.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace creact {
    struct AnimatedValue {
        Color color;
        float scalar = 0;
        float scalar2 = 0;
        LengthPercentage lp[2];
        bool present = false;
        CornerRadius corners[4];
        TransformList transform;
        ShadowSpec shadows[kMaxShadows];
        uint8_t layoutUnit = 0;
    };

    enum class MotionPhase : uint8_t {
        Idle,
        Before,
        Active,
        After,
    };

    struct TransitionEntry {
        AnimatableProp prop = AnimatableProp::Opacity;
        double startMs = 0;
        double durationMs = 0;
        double delayMs = 0;
        Easing easing;
        AnimatedValue from;
        AnimatedValue to;
        AnimatedValue reversingAdjustedStart;
        double reversingShorteningFactor = 1.0;
        MotionPhase phase = MotionPhase::Before;
    };

    struct KeyframeBase {
        std::shared_ptr<const KeyframeTracks> tracks;
        std::vector<AnimatedValue> values;
        std::vector<PropValue> raw;
    };

    struct AnimationEntry {
        AnimationSpec spec;
        double startMs = 0;
        std::optional<double> pausedAtMs;
        MotionPhase phase = MotionPhase::Idle;
        double lastIteration = 0;
        bool applied = false;
        KeyframeBase base;
    };

    struct NodeAnimator {
        std::vector<TransitionEntry> transitions;
        std::vector<AnimationEntry> animations;
        bool tickRegistered = false;
        std::string transitionKey;
        std::vector<TransitionSpec> transitionSpecs;
        std::string animationKey;
        std::vector<AnimationSpec> animationSpecs;
    };

    double nowMs();

    void setNowMsOverrideForTesting(double (*clock)());
}

#endif
