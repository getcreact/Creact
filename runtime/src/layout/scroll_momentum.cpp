#include "layout/layout.h"

#include "layout/layout_impl.h"
#include "layout/scroll_anchor.h"
#include "layout/scroll_axis_motion.h"
#include "layout/scroll_physics.h"
#include "layout/scrollbar.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        constexpr float kMinVelocity = 10.0f;
        constexpr float kSpringStiffness = 220.0f;
        constexpr float kSpringDamping = 24.0f;
        constexpr float kSpringRestDistance = 0.5f;
        constexpr float kMaxSpringStep = 1.0f / 240.0f;
        constexpr float kMaxSpringFrame = 0.5f;
        constexpr float kIdleCap = 1.0e6f;

        float easeOutCubic(float t) {
            const float u = 1.0f - t;

            return 1.0f - u * u * u;
        }

        float easeInOutCubic(float t) {
            if (t < 0.5f) return 4.0f * t * t * t;

            const float u = -2.0f * t + 2.0f;

            return 1.0f - u * u * u * 0.5f;
        }

        bool outOfRange(const AxisMotion &a) {
            return a.pos < 0.0f || a.pos > a.maxScroll;
        }

        float bound(const AxisMotion &a) {
            return a.pos < 0.0f ? 0.0f : a.maxScroll;
        }

        void restAt(const AxisMotion &a, float target) {
            a.pos = target;
            a.velocity = 0.0f;
            a.elastic = false;
        }

        void stepAnimation(const AxisMotion &a, float dt) {
            ScrollAnimation &an = a.anim;
            an.elapsed += dt;
            const float t = an.duration > 0.0f ? std::min(an.elapsed / an.duration, 1.0f) : 1.0f;
            const float k = an.easeInOut ? easeInOutCubic(t) : easeOutCubic(t);
            a.pos = t >= 1.0f ? an.to : an.from + (an.to - an.from) * k;
            a.velocity = 0.0f;
            if (t >= 1.0f) an.active = false;
        }

        void stepSpring(const AxisMotion &a, float target, float dt) {
            const float accel = -kSpringStiffness * (a.pos - target) - kSpringDamping * a.velocity;
            a.velocity += accel * dt;
            a.pos += a.velocity * dt;
        }

        bool settle(const AxisMotion &a, float dt) {
            const float target = bound(a);
            const bool above = a.pos > target;
            for (float left = std::min(dt, kMaxSpringFrame); left > 0.0f; left -= kMaxSpringStep) {
                stepSpring(a, target, std::min(left, kMaxSpringStep));
                if ((a.pos > target) != above || a.pos == target) {
                    restAt(a, target);

                    return false;
                }
            }

            a.pos = std::clamp(a.pos, -a.viewport, a.maxScroll + a.viewport);
            const bool atRest = std::fabs(a.pos - target) < kSpringRestDistance && std::fabs(a.velocity) < kMinVelocity;
            if (atRest) restAt(a, target);

            return !atRest;
        }

        bool coast(const AxisMotion &a, float friction, float dt) {
            if (a.velocity == 0.0f) return false;

            a.pos += a.velocity * dt;
            a.velocity *= std::exp(-friction * dt);
            if (outOfRange(a) && !a.elastic) {
                a.pos = bound(a);
                a.velocity = 0.0f;
            } else if (std::fabs(a.velocity) < kMinVelocity && !outOfRange(a)) {
                a.velocity = 0.0f;
                a.elastic = false;
            }

            return true;
        }

        bool tickAxis(const AxisMotion &a, const ScrollMotion &m, float dt) {
            if (a.anim.active) {
                stepAnimation(a, dt);

                return true;
            }

            if (m.held) {
                a.velocity = 0.0f;

                return false;
            }

            if (!outOfRange(a)) return coast(a, m.friction, dt);

            if (!a.elastic) {
                a.pos = std::clamp(a.pos, 0.0f, a.maxScroll);
                a.velocity = 0.0f;

                return true;
            }

            return m.holdSeconds > 0.0f || settle(a, dt);
        }

        bool tickContainer(PrimitiveNode *n, const ScrollPhysics &physics, float dt) {
            ScrollMotion &m = n->scroll.editMotion();
            m.overlayScrollbars = physics.overlayScrollbars;
            m.darkScheme = physics.darkScheme;
            const float beforeX = n->layout.scrollX;
            const float beforeY = n->layout.scrollY;
            const bool movingY = tickAxis(axisMotionY(n), m, dt);
            const bool movingX = tickAxis(axisMotionX(n), m, dt);
            m.holdSeconds = std::max(0.0f, m.holdSeconds - dt);
            const bool moved = n->layout.scrollX != beforeX || n->layout.scrollY != beforeY;
            m.idleSeconds = moved ? 0.0f : std::min(m.idleSeconds + dt, kIdleCap);
            rememberScrollAnchor(n);
            const bool fading = tickScrollbar(n, dt);

            return movingX || movingY || moved || fading;
        }
    }

    bool Layout::tickScrollMomentum(float dt) {
        if (dt <= 0.0f) return false;

        const ScrollPhysics physics = scrollPhysicsFor(impl_->conventions);
        bool anyActive = false;
        for (PrimitiveNode *n: impl_->scrollContainers) {
            if (n && tickContainer(n, physics, dt)) anyActive = true;
        }

        return anyActive;
    }
}
