#include "host/host_tree.h"

#include "layout/scroll_extent.h"
#include "layout/scroll_physics.h"

#include <cmath>

namespace creact {
    namespace {
        float finiteOrKeep(float v) {
            return std::isfinite(v) ? v : NAN;
        }

        void jumpUnclamped(PrimitiveNode *node, float x, float y) {
            ScrollMotion &m = node->scroll.editMotion();
            if (!std::isnan(x)) {
                node->layout.scrollX = x;
                node->layout.scrollVelocityX = 0.0f;
                m.animX.active = false;
                m.elasticX = false;
            }

            if (!std::isnan(y)) {
                node->layout.scrollY = y;
                node->layout.scrollVelocity = 0.0f;
                m.animY.active = false;
                m.elasticY = false;
            }

            noteScrolled(node);
        }

        void jumpClamped(PrimitiveNode *node, float x, float y) {
            animateScrollTo(node, x, y, 0.0f, false);
        }
    }

    PrimitiveNode *HostTree::scrollable(uint32_t handle) {
        PrimitiveNode *node = nodeForHandle(handle);

        return node && keepsScrollOffset(node) ? node : nullptr;
    }

    void HostTree::scrollBy(uint32_t handle, float dx, float dy) {
        PrimitiveNode *node = scrollable(handle);
        if (!node) return;

        scrollTo(handle, scrollDestinationX(node) + dx, scrollDestinationY(node) + dy);
    }

    void HostTree::scrollTo(uint32_t handle, float x, float y) {
        PrimitiveNode *node = scrollable(handle);
        if (!node) return;

        x = finiteOrKeep(x);
        y = finiteOrKeep(y);
        if (node->scroll.style.smooth) {
            smoothScroll(node, x, y);
        } else if (layout_.isGeometryStale()) {
            jumpUnclamped(node, x, y);
        } else {
            jumpClamped(node, x, y);
            redrawRequested_ = true;
        }
    }

    void HostTree::smoothScrollTo(uint32_t handle, float x, float y) {
        if (PrimitiveNode *node = scrollable(handle)) smoothScroll(node, finiteOrKeep(x), finiteOrKeep(y));
    }

    void HostTree::smoothScroll(PrimitiveNode *node, float x, float y) {
        creact::smoothScrollTo(node, x, y, scrollPhysicsFor(layout_.conventions()));
    }
}
