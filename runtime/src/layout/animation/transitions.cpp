#include "layout/animation/transitions.h"

#include "layout/animation/animated_interpolation.h"
#include "layout/animation/animated_props.h"
#include "layout/props/cascade.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace creact {
    namespace {
        const TransitionEntry *findTransition(const PrimitiveNode *node, AnimatableProp prop) {
            if (!node->animator) return nullptr;

            const std::vector<TransitionEntry> &transitions = node->animator->transitions;
            const auto it = std::ranges::find(transitions, prop, &TransitionEntry::prop);

            return it == transitions.end() ? nullptr : &*it;
        }

        double activeMsOf(const TransitionEntry &tr, double nowMs) {
            return nowMs - (tr.startMs + tr.delayMs);
        }

        void emit(const MotionContext &ctx, MotionEventType type, PrimitiveNode *node, AnimatableProp prop,
                  double elapsedMs) {
            for (const char *name: transitionEventNames(prop)) ctx.emit(type, node, name, elapsedMs);
        }

        double progressAt(const TransitionEntry &tr, double nowMs) {
            const double active = activeMsOf(tr, nowMs);
            if (active < 0.0) return easeApply(tr.easing, 0.0, true);

            const double raw = tr.durationMs > 0 ? std::min(active / tr.durationMs, 1.0) : 1.0;

            return easeApply(tr.easing, raw);
        }

        void cancelTransition(PrimitiveNode *node, AnimatableProp prop, double nowMs, const MotionContext &ctx) {
            const TransitionEntry *tr = findTransition(node, prop);
            if (!tr) return;

            emit(ctx, MotionEventType::TransitionCancel, node, prop,
                 std::clamp(activeMsOf(*tr, nowMs), 0.0, std::max(tr->durationMs, 0.0)));
            std::erase_if(node->animator->transitions, [&](const TransitionEntry &e) { return e.prop == prop; });
        }

        void startTransition(PrimitiveNode *node, const TransitionEntry &entry, const MotionContext &ctx) {
            node->animator->transitions.push_back(entry);
            emit(ctx, MotionEventType::TransitionRun, node, entry.prop,
                 elapsedAtStartMs(entry.delayMs, entry.durationMs));
            if (entry.delayMs > 0) writeAnimatedProp(node, entry.prop, entry.from);
        }

        TransitionEntry makeEntry(AnimatableProp prop, const TransitionSpec &spec, const AnimatedValue &from,
                                  const AnimatedValue &to, double nowMs, const MotionContext &ctx) {
            TransitionEntry e;
            e.prop = prop;
            e.startMs = nowMs;
            e.durationMs = std::max(spec.durationMs, 0.0) * ctx.durationScale;
            e.delayMs = spec.delayMs * ctx.durationScale;
            e.easing = spec.easing;
            e.from = from;
            e.to = to;
            e.reversingAdjustedStart = from;

            return e;
        }

        void shortenReversal(TransitionEntry &next, const TransitionEntry &old, double nowMs) {
            const double factor = std::clamp(
                std::fabs(progressAt(old, nowMs) * old.reversingShorteningFactor + 1.0 - old.reversingShorteningFactor),
                0.0, 1.0);
            next.reversingAdjustedStart = old.to;
            next.reversingShorteningFactor = factor;
            next.durationMs *= factor;
            if (next.delayMs < 0) next.delayMs *= factor;
        }

        void reconcileProp(PrimitiveNode *node, const BaselineProp &base, const std::vector<TransitionSpec> &specs,
                           double nowMs, const MotionContext &ctx) {
            const AnimatableProp prop = base.prop;
            const AnimatedValue after = readAnimatedProp(node, prop);
            const AnimatedValue &shown = base.shown;
            const bool running = base.inFlight;
            const TransitionSpec *spec = findTransitionFor(specs, prop);
            const bool matches = spec && std::max(spec->durationMs, 0.0) + spec->delayMs > 0.0;
            if (running && sameAnimatedValue(prop, after, base.target)) {
                if (matches) writeAnimatedProp(node, prop, shown);
                else cancelTransition(node, prop, nowMs, ctx);

                return;
            }

            if (!matches || sameAnimatedValue(prop, shown, after) || !canInterpolate(prop, shown, after)) {
                if (running) cancelTransition(node, prop, nowMs, ctx);

                return;
            }

            TransitionEntry next = makeEntry(prop, *spec, shown, after, nowMs, ctx);
            if (running) {
                const TransitionEntry old = *findTransition(node, prop);
                if (sameAnimatedValue(prop, old.reversingAdjustedStart, after)) shortenReversal(next, old, nowMs);

                cancelTransition(node, prop, nowMs, ctx);
            }

            startTransition(node, next, ctx);
        }

        void settleProp(PrimitiveNode *node, AnimatableProp prop, const AnimatedValue &target,
                        const StyleTable *styles) {
            if (sharesShorthandSlot(prop)) applyCascadedKey(node, styles, animatablePropKey(prop));
            else writeAnimatedProp(node, prop, target);
        }

        MotionTickResult effectOf(AnimatableProp prop) {
            return {.paint = true, .inheritance = isInheritedProp(prop), .layout = isLayoutProp(prop)};
        }

        AnimatablePropSet runningProps(const PrimitiveNode *node) {
            AnimatablePropSet props;
            if (!node->animator) return props;

            for (const TransitionEntry &tr: node->animator->transitions) props.set(animatablePropIndex(tr.prop));

            return props;
        }

        BaselineProp shownProp(const PrimitiveNode *node, AnimatableProp prop) {
            BaselineProp base{.prop = prop, .shown = readAnimatedProp(node, prop)};
            base.target = base.shown;

            return base;
        }

        BaselineProp settledProp(PrimitiveNode *node, AnimatableProp prop, const StyleTable *styles) {
            BaselineProp base = shownProp(node, prop);
            if (const TransitionEntry *tr = findTransition(node, prop)) {
                base.inFlight = true;
                base.target = tr->to;
                settleProp(node, prop, tr->to, styles);
            }

            return base;
        }

        void beginTransition(PrimitiveNode *node, TransitionEntry &tr, const MotionContext &ctx) {
            tr.phase = MotionPhase::Active;
            emit(ctx, MotionEventType::TransitionStart, node, tr.prop, elapsedAtStartMs(tr.delayMs, tr.durationMs));
        }

        void finishTransition(PrimitiveNode *node, TransitionEntry &tr, const MotionContext &ctx) {
            settleProp(node, tr.prop, tr.to, ctx.styles);
            emit(ctx, MotionEventType::TransitionEnd, node, tr.prop, tr.durationMs);
            tr.phase = MotionPhase::After;
        }

        MotionTickResult advanceTransition(PrimitiveNode *node, TransitionEntry &tr, double nowMs,
                                           const MotionContext &ctx) {
            const double active = activeMsOf(tr, nowMs);
            if (active < 0.0) return {.active = true};

            if (tr.phase == MotionPhase::Before) beginTransition(node, tr, ctx);

            MotionTickResult result = effectOf(tr.prop);
            const double raw = tr.durationMs > 0 ? active / tr.durationMs : 1.0;
            if (raw >= 1.0) {
                finishTransition(node, tr, ctx);

                return result;
            }

            const float eased = float(easeApply(tr.easing, raw));
            writeAnimatedProp(node, tr.prop, interpolate(tr.prop, tr.from, tr.to, eased));
            result.active = true;

            return result;
        }

        template<typename Capture>
        TransitionBaseline collectBaseline(const AnimatablePropSet &props, Capture capture) {
            TransitionBaseline baseline;
            baseline.props.reserve(props.count());
            for (size_t i = 0; i < kAnimatablePropCount; ++i) {
                if (props.test(i)) baseline.props.push_back(capture(animatablePropAt(i)));
            }

            return baseline;
        }
    }

    TransitionBaseline captureTransitionBaseline(PrimitiveNode *node, const StyleTable *styles,
                                                 const AnimatablePropSet &candidates) {
        return collectBaseline(candidates | runningProps(node),
                               [&](AnimatableProp prop) { return settledProp(node, prop, styles); });
    }

    TransitionBaseline snapshotTransitionBaseline(const PrimitiveNode *node, const AnimatablePropSet &props) {
        return collectBaseline(props, [&](AnimatableProp prop) { return shownProp(node, prop); });
    }

    void reconcileTransitions(PrimitiveNode *node, const TransitionBaseline &baseline,
                              const std::vector<TransitionSpec> &specs, double nowMs, const MotionContext &ctx,
                              const AnimatablePropSet &skip) {
        for (const BaselineProp &base: baseline.props) {
            if (!skip.test(animatablePropIndex(base.prop))) reconcileProp(node, base, specs, nowMs, ctx);
            else if (base.inFlight) cancelTransition(node, base.prop, nowMs, ctx);
        }
    }

    MotionTickResult tickTransitions(PrimitiveNode *node, double nowMs, const MotionContext &ctx) {
        MotionTickResult result;
        std::vector<TransitionEntry> &transitions = node->animator->transitions;
        for (TransitionEntry &tr: transitions) result.merge(advanceTransition(node, tr, nowMs, ctx));
        std::erase_if(transitions, [](const TransitionEntry &tr) { return tr.phase == MotionPhase::After; });

        if (result.paint) node->dirtyPaint = true;

        return result;
    }
}
