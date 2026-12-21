#include "layout/yoga/auto_min_size.h"

#include "layout/yoga/display_mode.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/intrinsic_size.h"
#include "layout/yoga/layout_defaults.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <limits>

namespace creact {
    namespace {
        constexpr float kChangeEpsilon = 0.5f;
        constexpr float kNone = std::numeric_limits<float>::quiet_NaN();

        std::atomic<uint32_t> gPassCount{0};

        uint32_t nextPassStamp() {
            uint32_t stamp = 0;
            while (stamp == 0) stamp = gPassCount.fetch_add(1, std::memory_order_relaxed) + 1;

            return stamp;
        }

        bool isSet(float v) {
            return !std::isnan(v);
        }

        bool isFlexItem(const PrimitiveNode *n, const PrimitiveNode *parent) {
            return parent && parent->yoga && isFlexContainer(parent->layoutSpec.display) && isInFlow(n) &&
                   n->layoutSpec.display != DisplayMode::Contents;
        }

        float appliedMin(const LayoutSpec &spec, SizeAxis axis) {
            const AutoMinState &state = spec.autoMin();

            return isHorizontal(axis) ? state.width : state.height;
        }

        void rememberMin(LayoutSpec &spec, SizeAxis axis, float value) {
            AutoMinState &state = spec.editAutoMin();
            (isHorizontal(axis) ? state.width : state.height) = value;
        }

        void writeMin(PrimitiveNode *n, SizeAxis axis, float value) {
            rememberMin(n->layoutSpec, axis, value);
            float yogaValue = value;
            if (isSet(value) && isContentBox(n->yoga)) yogaValue = std::max(0.0f, value - paddingBorder(n->yoga, axis));

            if (isHorizontal(axis)) YGNodeStyleSetMinWidth(n->yoga, yogaValue);
            else YGNodeStyleSetMinHeight(n->yoga, yogaValue);
        }

        bool sameMin(float a, float b) {
            if (!isSet(a) || !isSet(b)) return !isSet(a) && !isSet(b);

            return std::fabs(a - b) < kChangeEpsilon;
        }

        float laidOutSize(YGNodeConstRef y, SizeAxis axis) {
            return isHorizontal(axis) ? YGNodeLayoutGetWidth(y) : YGNodeLayoutGetHeight(y);
        }

        bool isScrollContainer(const PrimitiveNode *n) {
            return n->overflow == OverflowMode::Hidden || n->overflow == OverflowMode::Scroll;
        }

        bool hasAutoMin(const PrimitiveNode *n) {
            if (isScrollContainer(n)) return false;

            return !sizedByContent(n->layoutSpec) || YGNodeStyleGetFlexShrink(n->yoga) > 0.0f;
        }

        float autoMinCap(YGNodeConstRef y, SizeAxis axis) {
            const float specified = styleSize(y, axis);
            const float hi = styleMax(y, axis);
            if (!isSet(specified)) return hi;

            return isSet(hi) ? std::min(specified, hi) : specified;
        }

        bool binds(float applied, float size, float target) {
            if (isSet(applied)) return size <= std::ceil(applied) + kChangeEpsilon;

            return size < target - kChangeEpsilon;
        }

        float bindingTarget(PrimitiveNode *n, SizeAxis axis, float applied, const IntrinsicSizes &sizes) {
            if (!hasAutoMin(n)) return kNone;

            const float size = laidOutSize(n->yoga, axis);
            const float cap = autoMinCap(n->yoga, axis);
            if (!isSet(applied) && isSet(cap) && size >= cap - kChangeEpsilon) return kNone;

            float target = sizes.minContent(n, axis);
            if (isSet(cap)) target = std::min(target, cap);

            if (!(target > 0.0f)) return kNone;

            return !isSet(size) || binds(applied, size, target) ? target : kNone;
        }

        bool updateAxis(PrimitiveNode *n, SizeAxis axis, bool isMainAxisOfItem, const IntrinsicSizes &sizes) {
            const float applied = appliedMin(n->layoutSpec, axis);
            if (minDeclared(n->layoutSpec, axis)) {
                if (isSet(applied)) rememberMin(n->layoutSpec, axis, kNone);

                return false;
            }

            const float target = isMainAxisOfItem ? bindingTarget(n, axis, applied, sizes) : kNone;
            if (sameMin(target, applied)) return false;

            writeMin(n, axis, target);

            return true;
        }

        bool takesMaxContentBasis(const PrimitiveNode *n, bool rowItem) {
            return rowItem && isScrollContainer(n) && sizedByContent(n->layoutSpec) &&
                   !isSet(styleSize(n->yoga, SizeAxis::Horizontal));
        }

        void writeBasis(PrimitiveNode *n, float value) {
            n->layoutSpec.editAutoMin().basis = value;
            if (!isSet(value)) {
                YGNodeStyleSetFlexBasisAuto(n->yoga);

                return;
            }

            const float edges = isContentBox(n->yoga) ? paddingBorder(n->yoga, SizeAxis::Horizontal) : 0.0f;
            YGNodeStyleSetFlexBasis(n->yoga, std::max(0.0f, value - edges));
        }

        bool updateBasis(PrimitiveNode *n, bool rowItem, const IntrinsicSizes &sizes) {
            const float target = takesMaxContentBasis(n, rowItem) ? sizes.maxContent(n, SizeAxis::Horizontal) : kNone;
            if (sameMin(target, n->layoutSpec.autoMin().basis)) return false;

            writeBasis(n, target);

            return true;
        }

        bool updateItem(PrimitiveNode *n, PrimitiveNode *container, bool item, const IntrinsicSizes &sizes) {
            const SizeAxis main = item && mainAxisIsRow(container) ? SizeAxis::Horizontal : SizeAxis::Vertical;
            const bool rowItem = item && main == SizeAxis::Horizontal;
            const bool changedW = updateAxis(n, SizeAxis::Horizontal, rowItem, sizes);
            const bool changedH = updateAxis(n, SizeAxis::Vertical, item && main == SizeAxis::Vertical, sizes);
            const bool changedBasis = updateBasis(n, rowItem, sizes);

            return changedW || changedH || changedBasis;
        }

        bool updateNode(PrimitiveNode *n, PrimitiveNode *container, const IntrinsicSizes &sizes) {
            const bool item = isFlexItem(n, container);
            if (!hasAppliedAutoMin(n->layoutSpec) && (!item || !container->layoutSpec.childrenNeedAutoMin))
                return false;

            return updateItem(n, container, item, sizes);
        }

        bool walk(PrimitiveNode *n, PrimitiveNode *container, const IntrinsicSizes &sizes) {
            bool changed = n->yoga && updateNode(n, container, sizes);
            if (hasMeasureFunc(n->type) || n->layoutSpec.display == DisplayMode::None) return changed;

            PrimitiveNode *childParent = n->layoutSpec.display == DisplayMode::Contents ? container : n;
            for (PrimitiveNode *c: n->children) changed = walk(c, childParent, sizes) || changed;

            return changed;
        }
    }

    bool hasAppliedAutoMin(const LayoutSpec &spec) {
        const AutoMinState &state = spec.autoMin();

        return isSet(state.width) || isSet(state.height) || isSet(state.basis);
    }

    void forgetContentBasis(LayoutSpec &spec) {
        if (spec.hasAutoMin()) spec.editAutoMin().basis = kNone;
    }

    bool sizedByContent(const LayoutSpec &spec) {
        return !spec.flexBasisSet && !isSet(spec.flex);
    }

    bool applyAutoMinSizes(PrimitiveNode *root) {
        if (!root || usesNativeDefaults(root)) return false;

        return walk(root, nullptr, IntrinsicSizes(nextPassStamp()));
    }
}
