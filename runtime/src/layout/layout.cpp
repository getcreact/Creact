#include "layout/layout.h"

#include "layout/fixed_hoisting.h"
#include "layout/inheritance.h"
#include "layout/layout_impl.h"
#include "layout/layout_pass.h"
#include "layout/scroll_anchor.h"
#include "layout/text_measure.h"
#include "layout/yoga/auto_min_size.h"
#include "layout/yoga/flow.h"
#include "layout/yoga/layout_defaults.h"
#include "layout/yoga/mixed_lengths.h"
#include "layout/yoga/preferred_size.h"
#include "render/style/animator.h"

#include <yoga/Yoga.h>

#include <memory>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr int kMaxMixedLengthPasses = 8;

        void placeYogaNodesIfNeeded(Layout::Impl &impl, PrimitiveNode *root) {
            if (impl.context.features.outOfFlowNodes == 0 && !impl.placementStale) return;

            hoistFixedYogaNodes(root);
            impl.placementStale = false;
        }
    }

    Layout::Layout() : impl_(std::make_unique<Impl>()) {
        YGConfigSetContext(impl_->yogaConfig.get(), &impl_->context);
    }

    Layout::~Layout() = default;

    void Layout::setMeasureGlyphSource(MeasureGlyphSource *glyphs) {
        impl_->context.measureGlyphs = glyphs;
    }

    void Layout::setStyleTable(StyleTable *table) {
        impl_->styleTable = table;
    }

    void Layout::setKeyframeTable(KeyframeTable *table) {
        impl_->keyframeTable = table;
    }

    void Layout::markDirty() {
        impl_->markGeometryStale();
        impl_->inheritanceStaleEverywhere = true;
    }

    bool Layout::isDirty() const {
        return impl_->dirty;
    }

    void Layout::setConventions(const PlatformConventions *conventions) {
        impl_->conventions = conventions;
    }

    const PlatformConventions *Layout::conventions() const {
        return impl_->conventions;
    }

    void Layout::useBrowserLayout() {
        useBrowserDefaults(impl_->yogaConfig.get());
    }

    bool Layout::takeDirty() {
        const bool d = impl_->dirty;
        impl_->dirty = false;

        return d;
    }

    bool Layout::isGeometryStale() const {
        return impl_->geometryStale;
    }

    void Layout::attach(PrimitiveNode *n) {
        if (!n || n->yoga) return;

        impl_->markGeometryStale();
        n->yoga = YGNodeNewWithConfig(impl_->yogaConfig.get());
        YGNodeSetContext(n->yoga, n);
        if (hasMeasureFunc(n->type)) YGNodeSetMeasureFunc(n->yoga, measureTextOrImage);
        if (n->type == PrimitiveType::Text) YGNodeSetDirtiedFunc(n->yoga, noteTextDirtied);

        applyLayoutDefaults(n);
        initYogaNode(n);
        resolveItem(n);
    }

    void Layout::detach(PrimitiveNode *n) {
        if (!n) return;

        impl_->markGeometryStale();
        impl_->motionEvents.forget(n);
        if (n->yoga) forgetLayoutFeatures(*impl_, n);
        forgetScrollAnchor(n);
        if (n->animator) {
            if (n->animator->tickRegistered) std::erase(impl_->activeAnimators, n);

            n->animator.reset();
        }

        std::erase(impl_->scrollContainers, n);

        if (!n->yoga) return;

        if (YGNodeRef parent = YGNodeGetParent(n->yoga)) YGNodeRemoveChild(parent, n->yoga);

        YGNodeFree(n->yoga);
        n->yoga = nullptr;
    }

    void Layout::calculate(PrimitiveNode *root, float w, float h) {
        if (!root || !root->yoga) return;

        impl_->geometryStale = false;
        YGNodeStyleSetWidth(root->yoga, w);
        YGNodeStyleSetHeight(root->yoga, h);
        const LayoutSize viewport{w, h};
        const bool viewportChanged = std::exchange(impl_->context.viewport, viewport) != viewport;
        placeYogaNodesIfNeeded(*impl_, root);
        if (viewportChanged) resolveMixedLengths(impl_->mixedLengthNodes, viewport);
        resolvePercentHeights(impl_->percentHeightNodes);

        const bool hoisting = impl_->context.features.outOfFlowNodes != 0;
        bool autoMinsPending = layOutTree(root, w, h, hoisting);
        for (int pass = 0; pass < kMaxMixedLengthPasses; ++pass) {
            const bool lengthsChanged = resolveMixedLengths(impl_->mixedLengthNodes, viewport);
            const bool minimumsChanged = autoMinsPending && applyAutoMinSizes(root);
            if (!lengthsChanged && !minimumsChanged) break;

            autoMinsPending = layOutTree(root, w, h, hoisting);
        }
    }

    void Layout::calculateIfStale(PrimitiveNode *root, float w, float h) {
        if (!root || !root->yoga) return;

        if (impl_->geometryStale || YGNodeIsDirty(root->yoga)) calculate(root, w, h);
    }

    const LayoutFeatures &Layout::features() const {
        return impl_->context.features;
    }

    void Layout::resolveInheritance(PrimitiveNode *root) {
        const PlatformStyle platform = impl_->platformStyle();
        if (std::exchange(impl_->resolvedPlatform, platform) != platform) impl_->inheritanceStaleEverywhere = true;

        if (std::exchange(impl_->inheritanceStaleEverywhere, false)) creact::resolveInheritance(root, platform);
        else resolveStaleInheritance(root, platform);
    }
}
