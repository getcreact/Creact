#include "layout/layout_motion.h"

#include "layout/animation/animation.h"
#include "layout/animation/motion_specs.h"
#include "layout/layout_impl.h"
#include "layout/props/cascade.h"
#include "render/style/animator.h"
#include "render/style/style_table.h"

#include <algorithm>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        using PropList = std::vector<std::pair<std::string, PropValue>>;

        constexpr std::string_view kStartingPrefix = "starting:";

        bool isStartingKey(std::string_view key) {
            return key.size() > kStartingPrefix.size() && key.starts_with(kStartingPrefix);
        }

        PropList startingStyleOf(const PrimitiveNode *node, const StyleTable *styles) {
            PropList out;
            const auto add = [&](const PropList &entries) {
                for (const auto &[key, v]: entries) {
                    if (!isStartingKey(key)) continue;

                    std::string real = key.substr(kStartingPrefix.size());
                    if (std::ranges::find(out, real, &PropList::value_type::first) != out.end()) continue;

                    const PropValue *winner = cascadedValue(node, styles, key);
                    out.emplace_back(std::move(real), winner ? *winner : v);
                }
            };
            add(node->props.entries);
            if (!styles) return out;

            for (const std::string &cls: node->classNames) {
                if (const StyleRule *rule = styles->lookup(cls.c_str(), StyleTable::State::Normal)) {
                    add(rule->props.entries);
                }
            }

            return out;
        }

        void registerAnimator(Layout::Impl &impl, PrimitiveNode *node) {
            if (node->animator->tickRegistered) return;

            node->animator->tickRegistered = true;
            impl.activeAnimators.push_back(node);
        }

        MotionContext motionContext(Layout::Impl &impl) {
            return MotionContext{impl.keyframeTable, impl.styleTable, &impl.motionEvents, impl.motionDurationScale};
        }

        void applyStartingStyle(PrimitiveNode *node, const PropList &starting, const std::vector<TransitionSpec> &specs,
                                double now, const MotionContext &ctx) {
            for (const auto &[key, v]: starting) applyKey(node, key, v);
            const TransitionBaseline before = snapshotTransitionBaseline(node, coveredProps(specs));
            for (const std::string &key: starting | std::views::keys) applyCascadedKey(node, ctx.styles, key);
            reconcileTransitions(node, before, specs, now, ctx);
        }

        void updateTransitions(PrimitiveNode *node, const StyleTable *styles,
                               const std::optional<TransitionBaseline> &baseline, bool firstApply, double now,
                               const MotionContext &ctx) {
            const std::vector<TransitionSpec> &specs = node->animator->transitionSpecs;
            if (firstApply) {
                const PropList starting = startingStyleOf(node, styles);
                if (!starting.empty()) applyStartingStyle(node, starting, specs, now, ctx);
            } else if (baseline) {
                reconcileTransitions(node, *baseline, specs, now, ctx, animatedPropsOf(node, ctx));
            }
        }

        bool hasMotionSpecKey(const PropMap &props) {
            return std::ranges::any_of(props.entries, [](const auto &entry) { return isMotionSpecKey(entry.first); });
        }

        bool classesHaveTiming(const StyleTable *styles, const std::vector<std::string> &classNames) {
            if (!styles) return false;

            return std::ranges::any_of(classNames, [&](const std::string &cls) {
                const StyleRule *rule = styles->lookup(cls.c_str(), StyleTable::State::Normal);

                return rule && hasMotionSpecKey(rule->props);
            });
        }
    }

    AnimatablePropSet transitionCandidates(const PrimitiveNode *node, bool timingChanged) {
        if (timingChanged) return AnimatablePropSet().set();

        return coveredProps(node->animator->transitionSpecs);
    }

    void updateAnimator(Layout::Impl &impl, PrimitiveNode *node, const std::optional<TransitionBaseline> &baseline,
                        bool firstApply, bool timingChanged) {
        const bool animationsChanged = timingChanged && refreshMotionSpecs(node, impl.styleTable);
        const NodeAnimator *anim = node->animator.get();
        if (!anim) return;

        const MotionContext ctx = motionContext(impl);
        const double now = nowMs();
        updateTransitions(node, impl.styleTable, baseline, firstApply, now, ctx);
        if (animationsChanged || !anim->animations.empty()) setAnimationSpecs(node, anim->animationSpecs, ctx, now);

        registerAnimator(impl, node);
    }

    bool timingMayChange(const Layout::Impl &impl, const PrimitiveNode *node, const PropMap &diff,
                         const std::vector<std::string> *changedClasses) {
        if (hasMotionSpecKey(diff)) return true;

        if (!changedClasses) return false;

        return node->animator || classesHaveTiming(impl.styleTable, *changedClasses);
    }
}
