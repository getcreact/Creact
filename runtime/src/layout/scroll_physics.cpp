#include "layout/scroll_physics.h"

#include "layout/scroll_axis_motion.h"
#include "layout/scroll_extent.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr float kWheelStepSeconds = 0.15f;
        constexpr float kSmoothScrollSecondsPerRootPx = 0.015f;
        constexpr float kMinSmoothScrollSeconds = 0.15f;
        constexpr float kMaxSmoothScrollSeconds = 0.5f;
        constexpr float kRubberBandStart = 0.55f;
        constexpr float kRubberBandReach = 0.5f;
        constexpr float kRubberBandStepPx = 4.0f;

        void startAnimation(const AxisMotion &a, float to, float duration, bool easeInOut) {
            to = std::clamp(to, 0.0f, a.maxScroll);
            a.velocity = 0.0f;
            a.elastic = false;
            a.anim.active = false;
            if (duration <= 0.0f) a.pos = to;
            else if (to != a.pos) a.anim = ScrollAnimation{true, a.pos, to, 0.0f, duration, easeInOut};
        }

        void stopAxis(const AxisMotion &a) {
            a.anim.active = false;
            a.elastic = false;
            a.velocity = 0.0f;
            a.pos = std::clamp(a.pos, 0.0f, a.maxScroll);
        }

        float destination(const ScrollAnimation &anim, float pos) {
            return anim.active ? anim.to : pos;
        }

        ScrollPhysics profilePhysics(creact_scroll_profile profile) {
            using Wheel = ScrollPhysics::Wheel;
            switch (profile) {
                case CREACT_SCROLL_PROFILE_MACOS:
                    return {.wheel = Wheel::Jump, .elasticTouch = true, .elasticPrecise = true, .friction = 2.0f};
                case CREACT_SCROLL_PROFILE_GTK: return {.wheel = Wheel::Jump};
                case CREACT_SCROLL_PROFILE_ANDROID: return {.friction = 2.5f};
                case CREACT_SCROLL_PROFILE_IOS: return {.elasticTouch = true, .elasticPrecise = true, .friction = 2.0f};
                default: return {};
            }
        }
    }

    ScrollPhysics scrollPhysicsFor(const PlatformConventions *c) {
        if (!c) return profilePhysics(CREACT_SCROLL_PROFILE_DEFAULT);

        ScrollPhysics p = profilePhysics(c->scrollProfile);
        p.reducedMotion = c->reducedMotion;
        p.overlayScrollbars = c->scrollbarStyle == CREACT_SCROLLBAR_OVERLAY;
        p.darkScheme = c->colorScheme == CREACT_COLOR_SCHEME_DARK;
        if (p.reducedMotion) p.wheel = ScrollPhysics::Wheel::Jump;

        return p;
    }

    OverscrollBehavior overscrollBehavior(const PrimitiveNode *n, ScrollAxis axis) {
        return axis == ScrollAxis::X ? n->scroll.style.overscrollX : n->scroll.style.overscrollY;
    }

    void stopScrollMotion(PrimitiveNode *n) {
        ScrollMotion &m = n->scroll.editMotion();
        m.held = false;
        m.holdSeconds = 0.0f;
        stopAxis(axisMotionX(n));
        stopAxis(axisMotionY(n));
    }

    float scrollDestinationX(const PrimitiveNode *n) {
        return destination(n->scroll.motion().animX, n->layout.scrollX);
    }

    float scrollDestinationY(const PrimitiveNode *n) {
        return destination(n->scroll.motion().animY, n->layout.scrollY);
    }

    void animateScrollTo(PrimitiveNode *n, float x, float y, float durationSeconds, bool easeInOut) {
        if (!std::isnan(x)) startAnimation(axisMotionX(n), x, durationSeconds, easeInOut);

        if (!std::isnan(y)) startAnimation(axisMotionY(n), y, durationSeconds, easeInOut);

        noteScrolled(n);
    }

    void animateScrollBy(PrimitiveNode *n, float dx, float dy, const ScrollPhysics &physics) {
        const bool jump = physics.wheel == ScrollPhysics::Wheel::Jump || physics.reducedMotion;
        const float x = dx != 0.0f ? scrollDestinationX(n) + dx : NAN;
        const float y = dy != 0.0f ? scrollDestinationY(n) + dy : NAN;
        animateScrollTo(n, x, y, jump ? 0.0f : kWheelStepSeconds, false);
    }

    float smoothScrollDuration(float distance) {
        const float seconds = std::sqrt(std::fabs(distance)) * kSmoothScrollSecondsPerRootPx;

        return std::clamp(seconds, kMinSmoothScrollSeconds, kMaxSmoothScrollSeconds);
    }

    void smoothScrollTo(PrimitiveNode *n, float x, float y, const ScrollPhysics &physics) {
        const float dx = std::isnan(x) ? 0.0f : std::clamp(x, 0.0f, maxProgrammaticScrollX(n)) - n->layout.scrollX;
        const float dy = std::isnan(y) ? 0.0f : std::clamp(y, 0.0f, maxProgrammaticScrollY(n)) - n->layout.scrollY;
        const float duration = physics.reducedMotion ? 0.0f
                                                     : smoothScrollDuration(std::max(std::fabs(dx), std::fabs(dy)));
        animateScrollTo(n, x, y, duration, true);
    }

    float rubberBand(float pos, float delta, float maxScroll, float viewport, bool elastic) {
        maxScroll = std::max(maxScroll, 0.0f);
        if (!elastic) return std::clamp(pos + delta, 0.0f, maxScroll);

        const float reach = std::max(viewport, 1.0f) * kRubberBandReach;
        const int steps = std::max(1, int(std::ceil(std::fabs(delta) / kRubberBandStepPx)));
        const float step = delta / float(steps);
        for (int i = 0; i < steps; ++i) {
            const bool outward = (pos <= 0.0f && step < 0.0f) || (pos >= maxScroll && step > 0.0f);
            if (!outward) {
                pos += step;
                continue;
            }

            const float over = pos < 0.0f ? -pos : std::max(0.0f, pos - maxScroll);
            const float k = kRubberBandStart * std::max(0.0f, 1.0f - over / reach);
            pos += step * k * k / kRubberBandStart;
        }

        return pos;
    }

    void noteScrolled(PrimitiveNode *n) {
        n->scroll.editMotion().idleSeconds = 0.0f;
    }
}
