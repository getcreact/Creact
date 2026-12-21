#ifndef CREACT_LAYOUT_ANIMATION_MOTION_CONTEXT_H
#define CREACT_LAYOUT_ANIMATION_MOTION_CONTEXT_H

#include "layout/animation/motion_events.h"

#include <algorithm>
#include <string>
#include <utility>

namespace creact {
    class KeyframeTable;
    class StyleTable;

    inline double secondsWithoutNegativeZero(double ms) {
        return ms / 1000.0 + 0.0;
    }

    struct MotionContext {
        const KeyframeTable *keyframes = nullptr;
        const StyleTable *styles = nullptr;
        MotionEventQueue *events = nullptr;
        double durationScale = 1.0;

        void emit(MotionEventType type, PrimitiveNode *node, std::string name, double elapsedMs) const {
            if (events) events->push({type, node, std::move(name), secondsWithoutNegativeZero(elapsedMs)});
        }
    };

    struct MotionTickResult {
        bool active = false;
        bool paint = false;
        bool inheritance = false;
        bool layout = false;

        void merge(const MotionTickResult &o) {
            active = active || o.active;
            paint = paint || o.paint;
            inheritance = inheritance || o.inheritance;
            layout = layout || o.layout;
        }
    };

    inline double elapsedAtStartMs(double delayMs, double activeMs) {
        return std::max(std::min(-delayMs, activeMs), 0.0);
    }
}

#endif
