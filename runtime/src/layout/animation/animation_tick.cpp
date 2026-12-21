#include "layout/animation/animation.h"
#include "layout/animation/transitions.h"
#include "layout/layout_impl.h"
#include "layout/yoga/box_sizing.h"

#include <algorithm>

namespace creact {
    bool Layout::tickAnimations(double now) {
        auto &nodes = impl_->activeAnimators;
        const bool advancedAny = !nodes.empty();
        const MotionContext ctx{
            impl_->keyframeTable, impl_->styleTable, &impl_->motionEvents, impl_->motionDurationScale
        };
        MotionTickResult frame;
        size_t kept = 0;
        for (PrimitiveNode *n: nodes) {
            if (!n || !n->animator) continue;

            const LayoutFeatures before = layoutFeaturesOf(n);
            MotionTickResult node = tickNodeAnimations(n, ctx, now);
            node.merge(tickTransitions(n, now, ctx));
            trackLayoutFeatures(*impl_, n, before);
            if (node.layout) syncBoxSizing(n);
            frame.merge(node);
            if (node.active) nodes[kept++] = n;
            else n->animator->tickRegistered = false;
        }
        nodes.resize(kept);

        if (frame.layout) impl_->markGeometryStale();

        if (frame.inheritance) {
            impl_->inheritanceDirty = true;
            impl_->inheritanceStaleEverywhere = true;
        }

        return advancedAny;
    }

    bool Layout::takeInheritanceDirty() {
        const bool d = impl_->inheritanceDirty;
        impl_->inheritanceDirty = false;

        return d;
    }

    std::vector<MotionDispatch> Layout::takeMotionEvents() {
        return impl_->motionEvents.drain();
    }

    bool Layout::hasMotionEvents() const {
        return !impl_->motionEvents.empty();
    }

    void Layout::setMotionDurationScale(double scale) {
        impl_->motionDurationScale = std::max(scale, 0.0);
    }
}
