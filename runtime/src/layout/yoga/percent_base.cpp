#include "layout/yoga/percent_base.h"

#include "layout/yoga/yoga_insets.h"

#include <algorithm>

namespace creact {
    namespace {
        float horizontalInset(YGNodeConstRef n, bool withPadding) {
            return withPadding ? horizontalPaddingBorder(n) : horizontalBorder(n);
        }

        float verticalInset(YGNodeConstRef n, bool withPadding) {
            return withPadding ? verticalPaddingBorder(n) : verticalBorder(n);
        }

        LayoutSize innerSize(YGNodeConstRef n, bool withPadding) {
            return {
                std::max(0.0f, YGNodeLayoutGetWidth(n) - horizontalInset(n, withPadding)),
                std::max(0.0f, YGNodeLayoutGetHeight(n) - verticalInset(n, withPadding))
            };
        }

        bool hasPositionType(YGNodeConstRef n, YGPositionType type) {
            return YGNodeStyleGetPositionType(n) == type;
        }

        YGNodeRef containingNode(YGNodeRef n) {
            YGNodeRef parent = YGNodeGetParent(n);
            if (!hasPositionType(n, YGPositionTypeAbsolute)) return parent;

            while (parent && YGNodeGetParent(parent) && hasPositionType(parent, YGPositionTypeStatic) &&
                   !YGNodeGetAlwaysFormsContainingBlock(parent)) {
                parent = YGNodeGetParent(parent);
            }

            return parent;
        }

        LayoutSize containingBlock(YGNodeRef n, LayoutSize viewport) {
            YGNodeRef container = containingNode(n);
            if (!container) return viewport;

            return innerSize(container, !hasPositionType(n, YGPositionTypeAbsolute));
        }

        bool parentIsRow(YGNodeRef n) {
            YGNodeRef parent = YGNodeGetParent(n);
            if (!parent) return false;

            const YGFlexDirection dir = YGNodeStyleGetFlexDirection(parent);

            return dir == YGFlexDirectionRow || dir == YGFlexDirectionRowReverse;
        }
    }

    LayoutSize percentBaseFor(YGNodeRef n, MixedLengthProp prop, LayoutSize viewport) {
        if (prop == MixedLengthProp::Gap) return innerSize(n, true);

        const LayoutSize cb = containingBlock(n, viewport);
        if (prop != MixedLengthProp::FlexBasis) return cb;

        const float main = parentIsRow(n) ? cb.w : cb.h;

        return {main, main};
    }
}
