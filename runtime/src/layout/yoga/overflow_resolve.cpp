#include "layout/yoga/overflow_resolve.h"

#include <yoga/Yoga.h>

namespace creact {
    namespace {
        YGOverflow yogaOverflow(OverflowMode m) {
            switch (m) {
                case OverflowMode::Hidden: return YGOverflowHidden;
                case OverflowMode::Scroll: return YGOverflowScroll;
                case OverflowMode::Visible:
                case OverflowMode::Clip: return YGOverflowVisible;
            }

            return YGOverflowVisible;
        }

        bool scrollContainerAxis(OverflowMode m) {
            return m == OverflowMode::Hidden || m == OverflowMode::Scroll;
        }

        OverflowMode besideScrollContainer(OverflowMode m) {
            if (m == OverflowMode::Visible) return OverflowMode::Scroll;

            return m == OverflowMode::Clip ? OverflowMode::Hidden : m;
        }

        OverflowMode clippedByPaint(OverflowMode m) {
            return m == OverflowMode::Visible ? OverflowMode::Clip : m;
        }

        OverflowMode boxOverflow(OverflowMode x, OverflowMode y) {
            for (const OverflowMode m: {OverflowMode::Scroll, OverflowMode::Hidden, OverflowMode::Clip}) {
                if (x == m || y == m) return m;
            }

            return OverflowMode::Visible;
        }
    }

    void resolveOverflow(PrimitiveNode *n) {
        const PrimitiveNode::OverflowSpec &spec = n->overflowSpec;
        const OverflowMode both = spec.both.value_or(OverflowMode::Visible);
        OverflowMode x = spec.x.value_or(both);
        OverflowMode y = spec.y.value_or(both);
        const bool boxX = scrollContainerAxis(x);
        const bool boxY = scrollContainerAxis(y);
        if (boxY) x = besideScrollContainer(x);
        if (boxX) y = besideScrollContainer(y);

        if (n->layoutSpec.containPaint) {
            x = clippedByPaint(x);
            y = clippedByPaint(y);
        }

        if (n->layoutSpec.display == DisplayMode::Contents) x = y = OverflowMode::Visible;

        n->overflowX = x;
        n->overflowY = y;
        n->overflow = boxOverflow(x, y);
        YGNodeStyleSetOverflow(n->yoga, yogaOverflow(n->overflow));
    }
}
