#include "input/router/keyboard_scroll.h"

#include "input/command_modifiers.h"
#include "input/router/scroll.h"
#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"
#include "render/node_transform.h"
#include "render/primitive_node.h"

#include "creact/creact_event.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        constexpr float kArrowStepPx = 40.0f;

        struct KeyScroll {
            enum class Jump : uint8_t { None, ToStart, ToEnd };

            float dx = 0.0f;
            float dy = 0.0f;
            float pages = 0.0f;
            Jump jump = Jump::None;

            float directionY() const {
                if (jump == Jump::ToStart) return -1.0f;

                if (jump == Jump::ToEnd) return 1.0f;

                return pages != 0.0f ? pages : dy;
            }
        };

        std::optional<KeyScroll> keyScrollFor(std::string_view key, bool shift) {
            if (key == "ArrowDown") return KeyScroll{.dy = kArrowStepPx};

            if (key == "ArrowUp") return KeyScroll{.dy = -kArrowStepPx};

            if (key == "ArrowRight") return KeyScroll{.dx = kArrowStepPx};

            if (key == "ArrowLeft") return KeyScroll{.dx = -kArrowStepPx};

            if (key == "PageDown" || (key == " " && !shift)) return KeyScroll{.pages = 1.0f};

            if (key == "PageUp" || (key == " " && shift)) return KeyScroll{.pages = -1.0f};

            if (key == "Home") return KeyScroll{.jump = KeyScroll::Jump::ToStart};

            if (key == "End") return KeyScroll{.jump = KeyScroll::Jump::ToEnd};

            return std::nullopt;
        }

        bool isRendered(const PrimitiveNode *n) {
            return n->layoutSpec.display != DisplayMode::None;
        }

        PrimitiveNode *firstScrollableToward(PrimitiveNode *n, float dx, float dy) {
            if (!n || !isRendered(n)) return nullptr;

            if (canScrollToward(n, dx, dy)) return n;

            for (PrimitiveNode *child: n->children) {
                if (PrimitiveNode *found = firstScrollableToward(child, dx, dy)) return found;
            }

            return nullptr;
        }

        PrimitiveNode *scrollTargetFor(PrimitiveNode *root, PrimitiveNode *start, const KeyScroll &step) {
            const float dirY = step.directionY();
            PrimitiveNode *chained = start ? nearestScrollableToward(start, step.dx, dirY) : nullptr;

            return chained ? chained : firstScrollableToward(root, step.dx, dirY);
        }

        float verticalDelta(const KeyScroll &step, const PrimitiveNode *target) {
            if (step.jump == KeyScroll::Jump::ToStart) return -scrollDestinationY(target);

            if (step.jump == KeyScroll::Jump::ToEnd) return maxScrollY(target) - scrollDestinationY(target);

            const float pageH = std::max(target->layout.h * kScrollPageFraction, kArrowStepPx);

            return step.dy + step.pages * pageH;
        }

        ScrollPhysics alwaysAnimated(const ScrollPhysics &physics) {
            ScrollPhysics animated = physics;
            animated.wheel = ScrollPhysics::Wheel::Animate;

            return animated;
        }

        float nearestDelta(float start, float end, float lo, float hi) {
            if (start >= lo && end <= hi) return 0.0f;

            if (start < lo && end > hi) return 0.0f;

            if (start < lo) return std::max(start - lo, end - hi);

            return std::min(end - hi, start - lo);
        }

        ScrollDelta deltaIntoView(const PrimitiveNode *node, const PrimitiveNode *scroller, float innerScrollX,
                                  float innerScrollY) {
            const BorderInsets b = borderInsets(scroller->paint);
            const float left = node->layout.x - scroller->layout.x - innerScrollX - scroller->layout.scrollX;
            const float top = node->layout.y - scroller->layout.y - innerScrollY - scroller->layout.scrollY;
            ScrollDelta delta;
            if (maxScrollX(scroller) > 0.0f) {
                delta.dx = nearestDelta(left, left + node->layout.w, b.left, scroller->layout.w - b.right);
            }

            if (maxScrollY(scroller) > 0.0f) {
                delta.dy = nearestDelta(top, top + node->layout.h, b.top, scroller->layout.h - b.bottom);
            }

            return delta;
        }
    }

    bool scrollIntoViewNearest(PrimitiveNode *node) {
        if (!node || node->layout.w <= 0.0f || node->layout.h <= 0.0f) return false;

        bool moved = false;
        float innerScrollX = 0.0f;
        float innerScrollY = 0.0f;
        for (PrimitiveNode *s = node->parent; s; s = s->parent) {
            if (!hasScrollableOverflow(s)) continue;

            const ScrollDelta delta = deltaIntoView(node, s, innerScrollX, innerScrollY);
            if (!delta.none() && scrollBy(s, delta.dx, delta.dy)) moved = true;

            innerScrollX += s->layout.scrollX;
            innerScrollY += s->layout.scrollY;
        }

        return moved;
    }

    bool keyboardScroll(PrimitiveNode *root, PrimitiveNode *start, std::string_view key, uint16_t modifiers,
                        const ScrollPhysics &physics) {
        if (modifiers & kCommandModifiers) return false;

        const std::optional<KeyScroll> step = keyScrollFor(key, (modifiers & CREACT_KMOD_SHIFT) != 0);
        if (!step) return false;

        PrimitiveNode *target = scrollTargetFor(root, start, *step);
        if (!target) return false;

        const float fromX = scrollDestinationX(target);
        const float fromY = scrollDestinationY(target);
        animateScrollBy(target, step->dx, verticalDelta(*step, target), alwaysAnimated(physics));

        return scrollDestinationX(target) != fromX || scrollDestinationY(target) != fromY;
    }
}
