#include "layout/yoga/flex_item_fit.h"

#include "layout/yoga/auto_min_size.h"
#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/yoga_insets.h"

#include <yoga/Yoga.h>

#include <algorithm>

namespace creact {
    namespace {
        constexpr float kFitEpsilon = 0.5f;

        float innerMainSize(YGNodeConstRef y, bool horizontal) {
            if (horizontal) return YGNodeLayoutGetWidth(y) - horizontalPaddingBorder(y);

            return YGNodeLayoutGetHeight(y) - verticalPaddingBorder(y);
        }

        float marginBoxStart(const PrimitiveNode *n, bool horizontal) {
            return horizontal ? n->layout.x - YGNodeLayoutGetMargin(n->yoga, YGEdgeLeft)
                              : n->layout.y - YGNodeLayoutGetMargin(n->yoga, YGEdgeTop);
        }

        float marginBoxEnd(const PrimitiveNode *n, bool horizontal) {
            return horizontal ? n->layout.x + n->layout.w + YGNodeLayoutGetMargin(n->yoga, YGEdgeRight)
                              : n->layout.y + n->layout.h + YGNodeLayoutGetMargin(n->yoga, YGEdgeBottom);
        }
    }

    FlexItemFit::FlexItemFit(const PrimitiveNode *container) {
        if (!container->yoga || !isFlexContainer(container->layoutSpec.display)) return;

        measuring_ = true;
        horizontal_ = mainAxisIsRow(container);
        wraps_ = YGNodeStyleGetFlexWrap(container->yoga) != YGWrapNoWrap;
        room_ = innerMainSize(container->yoga, horizontal_) - kFitEpsilon;
    }

    void FlexItemFit::add(const PrimitiveNode *item) {
        if (needsAutoMin_) return;

        if (hasAppliedAutoMin(item->layoutSpec)) {
            needsAutoMin_ = true;

            return;
        }

        if (!measuring_ || !item->yoga || !isInFlow(item)) return;

        if (item->layoutSpec.display == DisplayMode::Contents || !sizedByContent(item->layoutSpec)) {
            needsAutoMin_ = true;

            return;
        }

        const float start = marginBoxStart(item, horizontal_);
        const float end = marginBoxEnd(item, horizontal_);
        if (wraps_) {
            needsAutoMin_ = end - start >= room_;

            return;
        }

        start_ = std::min(start_, start);
        end_ = std::max(end_, end);
        needsAutoMin_ = end_ - start_ >= room_;
    }

    bool FlexItemFit::mayNeedAutoMin() const {
        return needsAutoMin_;
    }
}
