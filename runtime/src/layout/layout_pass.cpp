#include "layout/layout_pass.h"

#include "layout/paint/border_geometry.h"
#include "layout/scroll_extent.h"
#include "layout/text_span_geometry.h"
#include "layout/yoga/auto_min_size.h"
#include "layout/yoga/block_flow.h"
#include "layout/yoga/flex_item_fit.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/yoga_insets.h"
#include "render/primitive_node.h"

#include <yoga/Yoga.h>

namespace creact {
    namespace {
        void copyContentInsets(PrimitiveNode *n) {
            if (!n->layoutSpec.hasPaddingOrBorder) {
                n->layout.padL = n->layout.padT = n->layout.padR = n->layout.padB = 0.0f;

                return;
            }

            n->layout.padL = paddingBorderAt(n->yoga, YGEdgeLeft);
            n->layout.padT = paddingBorderAt(n->yoga, YGEdgeTop);
            n->layout.padR = paddingBorderAt(n->yoga, YGEdgeRight);
            n->layout.padB = paddingBorderAt(n->yoga, YGEdgeBottom);
        }

        void copyBox(PrimitiveNode *n, float x, float y) {
            n->layout.x = x;
            n->layout.y = y;
            n->layout.w = YGNodeLayoutGetWidth(n->yoga);
            n->layout.h = YGNodeLayoutGetHeight(n->yoga);
            copyContentInsets(n);
        }

        void updateScrollExtent(PrimitiveNode *n) {
            if (keepsScrollOffset(n)) {
                clampScroll(n);

                return;
            }

            n->layout.contentH = n->layout.h;
            n->layout.contentW = n->layout.w;
            n->layout.scrollY = 0.0f;
            n->layout.scrollX = 0.0f;
        }

        const PrimitiveNode *hoistedParent(const PrimitiveNode *n) {
            const YGNodeRef yogaParent = YGNodeGetParent(n->yoga);
            if (!yogaParent || !n->parent || yogaParent == n->parent->yoga) return nullptr;

            return static_cast<const PrimitiveNode *>(YGNodeGetContext(yogaParent));
        }

        bool copyLayout(PrimitiveNode *n, float parentX, float parentY, bool hoisting);

        bool copyChildren(PrimitiveNode *n, float x, float y, bool hoisting) {
            if (n->children.empty()) return false;

            FlexItemFit fit(n);
            bool below = false;
            for (auto *c: n->children) {
                below = copyLayout(c, x, y, hoisting) || below;
                fit.add(c);
            }
            n->layoutSpec.childrenNeedAutoMin = fit.mayNeedAutoMin();

            return below || n->layoutSpec.childrenNeedAutoMin;
        }

        bool copyLayout(PrimitiveNode *n, float parentX, float parentY, bool hoisting) {
            if (!n || !n->yoga) return false;

            if (const PrimitiveNode *box = hoisting ? hoistedParent(n) : nullptr) {
                parentX = box->layout.x;
                parentY = box->layout.y;
            }

            const float x = parentX + YGNodeLayoutGetLeft(n->yoga) + autoMarginShift(n);
            const float y = parentY + YGNodeLayoutGetTop(n->yoga) + staticPositionShift(n);
            copyBox(n, x, y);
            resolveBorderRadius(n);
            bool needsAutoMin = false;
            if (!hasMeasureFunc(n->type)) {
                needsAutoMin = copyChildren(n, x, y, hoisting);
            } else if (!n->paint.text.spans.empty()) {
                placeTextSpans(n);
            }

            updateScrollExtent(n);

            return needsAutoMin;
        }
    }

    bool layOutTree(PrimitiveNode *root, float width, float height, bool hoisting) {
        YGNodeCalculateLayout(root->yoga, width, height, YGDirectionLTR);

        return copyLayout(root, 0.0f, 0.0f, hoisting) || hasAppliedAutoMin(root->layoutSpec);
    }
}
