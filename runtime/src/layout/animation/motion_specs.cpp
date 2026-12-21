#include "layout/animation/motion_specs.h"

#include "core/number_text.h"
#include "layout/props/cascade.h"
#include "render/style/animator.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        enum class TimingKey : size_t {
            Transition,
            TransitionProperty,
            TransitionDuration,
            TransitionTimingFunction,
            TransitionDelay,
            Animation,
            AnimationName,
            AnimationDuration,
            AnimationTimingFunction,
            AnimationDelay,
            AnimationIterationCount,
            AnimationDirection,
            AnimationFillMode,
            AnimationPlayState,
            Count,
        };

        const std::array<std::string, static_cast<size_t>(TimingKey::Count)> kTimingKeys = {
            "transition",
            "transitionProperty",
            "transitionDuration",
            "transitionTimingFunction",
            "transitionDelay",
            "animation",
            "animationName",
            "animationDuration",
            "animationTimingFunction",
            "animationDelay",
            "animationIterationCount",
            "animationDirection",
            "animationFillMode",
            "animationPlayState",
        };

        const std::string &timingKeyName(TimingKey key) {
            return kTimingKeys[static_cast<size_t>(key)];
        }

        std::string numberText(double value) {
            std::string text;
            appendNumberText(text, value);

            return text;
        }

        std::string specValue(const PrimitiveNode *node, const StyleTable *styles, TimingKey key) {
            const PropValue *v = cascadedValue(node, styles, timingKeyName(key));
            if (!v) return {};

            if (const auto *s = std::get_if<std::string>(v)) return *s;

            if (const auto *d = std::get_if<double>(v)) return numberText(*d);

            return {};
        }

        std::string joinedKey(std::initializer_list<std::string_view> parts) {
            std::string key;
            for (const std::string_view part: parts) {
                key += part;
                key += '\x1f';
            }

            return key;
        }

        struct TimingInput {
            std::string transition;
            TransitionLonghands transitionLonghands;
            std::string animation;
            AnimationLonghands animationLonghands;

            bool anyTransition() const {
                const TransitionLonghands &l = transitionLonghands;

                return !transition.empty() || !l.property.empty() || !l.duration.empty() || !l.timingFunction.empty() ||
                       !l.delay.empty();
            }

            bool anyAnimation() const { return !animation.empty() || !animationLonghands.name.empty(); }

            bool any() const { return anyTransition() || anyAnimation(); }

            std::string transitionKey() const {
                const TransitionLonghands &l = transitionLonghands;

                return joinedKey({transition, l.property, l.duration, l.timingFunction, l.delay});
            }

            std::string animationKey() const {
                const AnimationLonghands &l = animationLonghands;

                return joinedKey(
                    {animation, l.name, l.duration, l.timingFunction, l.delay, l.iterationCount, l.direction,
                     l.fillMode, l.playState});
            }
        };

        TimingInput readTiming(const PrimitiveNode *node, const StyleTable *styles) {
            const auto value = [&](TimingKey key) { return specValue(node, styles, key); };

            return {
                .transition = value(TimingKey::Transition),
                .transitionLonghands =
                    {value(TimingKey::TransitionProperty), value(TimingKey::TransitionDuration),
                     value(TimingKey::TransitionTimingFunction), value(TimingKey::TransitionDelay)},
                .animation = value(TimingKey::Animation),
                .animationLonghands = {
                    value(TimingKey::AnimationName), value(TimingKey::AnimationDuration),
                    value(TimingKey::AnimationTimingFunction), value(TimingKey::AnimationDelay),
                    value(TimingKey::AnimationIterationCount), value(TimingKey::AnimationDirection),
                    value(TimingKey::AnimationFillMode), value(TimingKey::AnimationPlayState)
                },
            };
        }

        void refreshTransitionSpecs(NodeAnimator &anim, const TimingInput &timing) {
            std::string key = timing.transitionKey();
            if (key == anim.transitionKey) return;

            anim.transitionSpecs = composeTransitionSpecs(timing.transition, timing.transitionLonghands);
            anim.transitionKey = std::move(key);
        }

        bool refreshAnimationSpecs(NodeAnimator &anim, const TimingInput &timing) {
            std::string key = timing.animationKey();
            if (key == anim.animationKey) return false;

            const bool hadAnimations = !anim.animationSpecs.empty();
            anim.animationSpecs = timing.anyAnimation()
                                      ? composeAnimationSpecs(timing.animation, timing.animationLonghands)
                                      : std::vector<AnimationSpec>{};
            anim.animationKey = std::move(key);

            return hadAnimations || !anim.animationSpecs.empty();
        }
    }

    bool isMotionSpecKey(std::string_view key) {
        return std::ranges::find(kTimingKeys, key) != kTimingKeys.end();
    }

    bool refreshMotionSpecs(PrimitiveNode *node, const StyleTable *styles) {
        const TimingInput timing = readTiming(node, styles);
        if (!node->animator && !timing.any()) return false;

        if (!node->animator) node->animator = std::make_unique<NodeAnimator>();

        refreshTransitionSpecs(*node->animator, timing);

        return refreshAnimationSpecs(*node->animator, timing);
    }
}
