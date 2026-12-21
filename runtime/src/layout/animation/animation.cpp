#include "layout/animation/animation.h"

#include "layout/animation/animation_timing.h"
#include "layout/animation/keyframe_playback.h"

#include <algorithm>

namespace creact {
    namespace {
        const Keyframes *keyframesOf(const AnimationEntry &a, const MotionContext &ctx) {
            if (a.spec.isNone() || !ctx.keyframes) return nullptr;

            return ctx.keyframes->lookup(a.spec.name);
        }

        double scaledDuration(const AnimationSpec &s, const MotionContext &ctx) {
            return std::max(s.durationMs, 0.0) * ctx.durationScale;
        }

        AnimationTiming timingOf(const AnimationEntry &a, const MotionContext &ctx, double nowMs) {
            const double localMs = a.pausedAtMs.value_or(nowMs) - a.startMs;

            return computeAnimationTiming(a.spec, scaledDuration(a.spec, ctx), a.spec.delayMs * ctx.durationScale,
                                          localMs);
        }

        bool isRunning(const AnimationEntry &a) {
            return a.phase == MotionPhase::Before || a.phase == MotionPhase::Active;
        }

        bool isPending(MotionPhase phase) {
            return phase == MotionPhase::Idle || phase == MotionPhase::Before;
        }

        void emit(const MotionContext &ctx, MotionEventType type, PrimitiveNode *node, const AnimationEntry &a,
                  double elapsedMs) {
            ctx.emit(type, node, a.spec.name, elapsedMs);
        }

        MotionTickResult revert(AnimationEntry &a, PrimitiveNode *node, const MotionContext &ctx) {
            if (!a.applied) return {};

            a.applied = false;
            const Keyframes *kf = keyframesOf(a, ctx);

            return kf ? revertKeyframes(keyframeTracksOf(*kf, *node), node, ctx.styles) : MotionTickResult{};
        }

        void emitPhaseEvents(PrimitiveNode *node, AnimationEntry &a, const AnimationTiming &t,
                             const MotionContext &ctx) {
            const MotionPhase prev = a.phase;
            const bool reachedActive = t.phase == MotionPhase::Active || t.phase == MotionPhase::After;
            if (isPending(prev) && reachedActive) {
                emit(ctx, MotionEventType::AnimationStart, node, a,
                     elapsedAtStartMs(a.spec.delayMs * ctx.durationScale, t.activeDuration));
            }

            if (prev == MotionPhase::Active && t.phase == MotionPhase::Active &&
                t.currentIteration != a.lastIteration) {
                emit(ctx, MotionEventType::AnimationIteration, node, a,
                     t.currentIteration * scaledDuration(a.spec, ctx));
            }

            if ((isPending(prev) || prev == MotionPhase::Active) && t.phase == MotionPhase::After) {
                emit(ctx, MotionEventType::AnimationEnd, node, a, t.activeDuration);
            }

            a.phase = t.phase;
            if (t.phase == MotionPhase::Active) a.lastIteration = t.currentIteration;
        }

        void applyPlayState(AnimationEntry &a, bool paused, double nowMs) {
            if (paused && !a.pausedAtMs) {
                a.pausedAtMs = nowMs;
            } else if (!paused && a.pausedAtMs) {
                a.startMs += nowMs - *a.pausedAtMs;
                a.pausedAtMs.reset();
            }
        }

        MotionTickResult sample(PrimitiveNode *node, AnimationEntry &a, const AnimationTiming &t, const Keyframes &kf) {
            if (!t.hasProgress) return {};

            a.applied = true;

            return applyKeyframesAt(keyframeTracksOf(kf, *node), a.base, t.progress, a.spec.easing,
                                    t.phase == MotionPhase::Before, node);
        }

        MotionTickResult sampleQuietly(PrimitiveNode *node, AnimationEntry &a, const AnimationTiming &t,
                                       const Keyframes &kf) {
            MotionTickResult r = sample(node, a, t, kf);
            r.active = false;

            return r;
        }

        bool holdsLastSample(const AnimationEntry &a, const AnimationTiming &t, bool wasFinished) {
            return (wasFinished && t.phase == MotionPhase::After) || (a.pausedAtMs && a.applied);
        }

        MotionTickResult resampleAll(PrimitiveNode *node, const MotionContext &ctx, double nowMs) {
            MotionTickResult result;
            for (AnimationEntry &a: node->animator->animations) {
                const Keyframes *kf = keyframesOf(a, ctx);
                if (kf) result.merge(sampleQuietly(node, a, timingOf(a, ctx, nowMs), *kf));
            }

            return result;
        }

        AnimationEntry reuseOrStart(std::vector<AnimationEntry> &previous, std::vector<bool> &reused,
                                    const AnimationSpec &spec, const MotionContext &ctx, double nowMs) {
            for (size_t i = 0; i < previous.size(); ++i) {
                if (reused[i] || previous[i].spec.name != spec.name) continue;

                reused[i] = true;
                AnimationEntry entry = std::move(previous[i]);
                entry.spec = spec;
                applyPlayState(entry, spec.paused, nowMs);
                if (entry.phase == MotionPhase::After && timingOf(entry, ctx, nowMs).phase != MotionPhase::After) {
                    entry.phase = MotionPhase::Idle;
                }

                return entry;
            }

            AnimationEntry entry;
            entry.startMs = nowMs;
            entry.spec = spec;
            applyPlayState(entry, spec.paused, nowMs);

            return entry;
        }
    }

    void setAnimationSpecs(PrimitiveNode *node, const std::vector<AnimationSpec> &specs, const MotionContext &ctx,
                           double nowMs) {
        NodeAnimator &anim = *node->animator;
        std::vector<AnimationEntry> previous = std::move(anim.animations);
        anim.animations.clear();
        std::vector<bool> reused(previous.size(), false);
        for (const AnimationSpec &spec: specs) {
            if (spec.isNone()) continue;

            AnimationEntry entry = reuseOrStart(previous, reused, spec, ctx, nowMs);
            if (const Keyframes *kf = keyframesOf(entry, ctx)) refreshKeyframeBase(*kf, node, ctx.styles, entry.base);

            anim.animations.push_back(std::move(entry));
        }

        for (size_t i = 0; i < previous.size(); ++i) {
            if (reused[i]) continue;

            AnimationEntry &gone = previous[i];
            if (keyframesOf(gone, ctx) && isRunning(gone)) {
                emit(ctx, MotionEventType::AnimationCancel, node, gone, timingOf(gone, ctx, nowMs).activeTime);
            }

            revert(gone, node, ctx);
        }

        for (AnimationEntry &a: anim.animations) {
            const Keyframes *kf = keyframesOf(a, ctx);
            if (kf && a.phase != MotionPhase::Idle) sample(node, a, timingOf(a, ctx, nowMs), *kf);
        }
    }

    MotionTickResult tickNodeAnimations(PrimitiveNode *node, const MotionContext &ctx, double nowMs) {
        MotionTickResult result;
        bool reverted = false;
        for (AnimationEntry &a: node->animator->animations) {
            const Keyframes *kf = keyframesOf(a, ctx);
            if (!kf) continue;

            const AnimationTiming t = timingOf(a, ctx, nowMs);
            const bool wasFinished = a.phase == MotionPhase::After;
            emitPhaseEvents(node, a, t, ctx);
            if (t.phase != MotionPhase::After && !a.pausedAtMs) result.active = true;

            if (!t.hasProgress) {
                reverted = reverted || a.applied;
                result.merge(revert(a, node, ctx));
            } else if (!holdsLastSample(a, t, wasFinished)) {
                result.merge(sampleQuietly(node, a, t, *kf));
            }
        }

        if (reverted) result.merge(resampleAll(node, ctx, nowMs));

        return result;
    }

    AnimatablePropSet animatedPropsOf(const PrimitiveNode *node, const MotionContext &ctx) {
        AnimatablePropSet props;
        if (!node->animator) return props;

        for (const AnimationEntry &a: node->animator->animations) {
            const Keyframes *kf = keyframesOf(a, ctx);
            if (kf && a.applied) props |= keyframePropsOf(keyframeTracksOf(*kf, *node));
        }

        return props;
    }
}
