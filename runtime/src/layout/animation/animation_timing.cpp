#include "layout/animation/animation_timing.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace creact {
    namespace {
        constexpr double kInf = std::numeric_limits<double>::infinity();

        bool isForwards(PlaybackDirection direction, double iteration) {
            const bool even = std::isinf(iteration) || std::fmod(iteration, 2.0) == 0.0;
            switch (direction) {
                case PlaybackDirection::Normal: return true;
                case PlaybackDirection::Reverse: return false;
                case PlaybackDirection::Alternate: return even;
                case PlaybackDirection::AlternateReverse: return !even;
            }

            return true;
        }

        double overallProgress(MotionPhase phase, double activeTime, double durationMs, double iterations) {
            if (durationMs <= 0.0) return phase == MotionPhase::Before ? 0.0 : iterations;

            return activeTime / durationMs;
        }

        double simpleProgress(double overall, bool endsIteration) {
            const double simple = std::isinf(overall) ? 0.0 : std::fmod(overall, 1.0);

            return simple == 0.0 && endsIteration ? 1.0 : simple;
        }

        double currentIteration(MotionPhase phase, double overall, double simple, double iterations) {
            if (phase == MotionPhase::After && std::isinf(iterations)) return kInf;

            return simple == 1.0 ? std::floor(overall) - 1.0 : std::floor(overall);
        }
    }

    AnimationTiming computeAnimationTiming(const AnimationSpec &spec, double durationMs, double delayMs,
                                           double localMs) {
        AnimationTiming t;
        const double iterations = spec.infinite ? kInf : std::max(spec.iterations, 0.0);
        const double activeDuration = (durationMs <= 0.0 || iterations == 0.0) ? 0.0 : durationMs * iterations;
        const double endTime = std::max(delayMs + activeDuration, 0.0);
        const double beforeBoundary = std::max(std::min(delayMs, endTime), 0.0);
        const double afterBoundary = std::max(std::min(delayMs + activeDuration, endTime), 0.0);
        t.activeDuration = activeDuration;

        double activeTime = 0;
        bool hasActiveTime = true;
        if (localMs < beforeBoundary) {
            t.phase = MotionPhase::Before;
            hasActiveTime = fillsBackwards(spec.fillMode);
            activeTime = std::max(localMs - delayMs, 0.0);
        } else if (localMs >= afterBoundary) {
            t.phase = MotionPhase::After;
            hasActiveTime = fillsForwards(spec.fillMode);
            activeTime = std::max(std::min(localMs - delayMs, activeDuration), 0.0);
        } else {
            t.phase = MotionPhase::Active;
            activeTime = localMs - delayMs;
        }

        t.activeTime = std::max(std::min(activeTime, activeDuration), 0.0);
        if (!hasActiveTime) return t;

        const double overall = overallProgress(t.phase, activeTime, durationMs, iterations);
        const bool endsIteration = t.phase != MotionPhase::Before && activeTime >= activeDuration &&
                                   iterations != 0.0 && overall != 0.0;
        const double simple = simpleProgress(overall, endsIteration);
        const double iteration = currentIteration(t.phase, overall, simple, iterations);
        t.currentIteration = iteration;
        t.progress = isForwards(spec.direction, iteration) ? simple : 1.0 - simple;
        t.hasProgress = true;

        return t;
    }
}
