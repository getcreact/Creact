#include "layout/layout.h"

#include "diagnostics/log.h"
#include "layout/animation/transitions.h"
#include "layout/inheritance.h"
#include "layout/layout_impl.h"
#include "layout/layout_motion.h"
#include "layout/props/cascade.h"
#include "layout/props/geometry_keys.h"
#include "layout/props/props_json.h"
#include "layout/scroll_extent.h"
#include "layout/yoga/box_sizing.h"
#include "render/style/style_table.h"

#include <yoga/Yoga.h>

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        bool isMeasured(const PrimitiveNode *node) {
            return node->type == PrimitiveType::Text || node->type == PrimitiveType::TextInput ||
                   node->type == PrimitiveType::Image || node->type == PrimitiveType::Svg;
        }

        void trackScrollContainer(Layout::Impl &impl, PrimitiveNode *node, bool wasScrollContainer) {
            const bool isScrollContainer = keepsScrollOffset(node);
            auto &v = impl.scrollContainers;
            if (isScrollContainer && !wasScrollContainer && std::ranges::find(v, node) == v.end()) v.push_back(node);

            if (wasScrollContainer && !isScrollContainer) std::erase(v, node);
        }

        bool entriesChangeGeometry(const PropMap &props, bool hasOutOfFlowNodes) {
            return std::ranges::any_of(
                props.entries, [&](const auto &entry) { return changesGeometry(entry.first, hasOutOfFlowNodes); });
        }

        bool classesChangeGeometry(const StyleTable *styles, const std::vector<std::string> &classNames,
                                   bool hasOutOfFlowNodes) {
            if (!styles) return false;

            return std::ranges::any_of(classNames, [&](const std::string &cls) {
                const StyleRule *rule = styles->lookup(cls.c_str(), StyleTable::State::Normal);

                return rule && entriesChangeGeometry(rule->props, hasOutOfFlowNodes);
            });
        }

        bool touchesGeometry(const Layout::Impl &impl, const PrimitiveNode *node, const PropMap &diff,
                             const std::vector<std::string> *changedClasses) {
            const bool hasOutOfFlowNodes = impl.context.features.outOfFlowNodes != 0;
            if (entriesChangeGeometry(diff, hasOutOfFlowNodes)) return true;

            if (!changedClasses) return false;

            return classesChangeGeometry(impl.styleTable, node->classNames, hasOutOfFlowNodes) ||
                   classesChangeGeometry(impl.styleTable, *changedClasses, hasOutOfFlowNodes);
        }

        void markGeometryChanged(Layout::Impl &impl, PrimitiveNode *node) {
            impl.markGeometryStale();
            syncBoxSizing(node);
            if (node->yoga && isMeasured(node)) YGNodeMarkDirty(node->yoga);
        }

        void markChanged(Layout::Impl &impl, PrimitiveNode *node, bool geometry) {
            node->dirtyPaint = true;
            impl.dirty = true;
            markStyleStale(node);
            if (geometry) markGeometryChanged(impl, node);
        }

        void applyDecoded(Layout::Impl &impl, PrimitiveNode *node, const PropMap &diff,
                          const std::vector<std::string> *classNames) {
            const bool wasScrollContainer = keepsScrollOffset(node);
            const LayoutFeatures previousFeatures = layoutFeaturesOf(node);
            const bool firstApply = !node->styleApplied;
            const std::vector<std::string> *changedClasses = classNames && *classNames != node->classNames ? classNames
                                                                                                           : nullptr;
            const bool timingChanged = timingMayChange(impl, node, diff, changedClasses);
            const bool inMotion = node->animator || timingChanged;
            const bool geometry = touchesGeometry(impl, node, diff, changedClasses);
            std::optional<TransitionBaseline> baseline;
            if (inMotion && !firstApply) {
                baseline = captureTransitionBaseline(node, impl.styleTable, transitionCandidates(node, timingChanged));
            }

            if (changedClasses) applyClassNames(node, impl.styleTable, *changedClasses);

            applyInlineDiff(node, impl.styleTable, diff);
            if (inMotion) updateAnimator(impl, node, baseline, firstApply, timingChanged);

            trackScrollContainer(impl, node, wasScrollContainer);
            trackLayoutFeatures(impl, node, previousFeatures);
            markChanged(impl, node, geometry);
            node->styleApplied = true;
        }
    }

    void Layout::applyProps(PrimitiveNode *node, std::string_view propsJson) {
        if (!node || propsJson.empty()) return;

        std::string error;
        const std::optional<DecodedProps> decoded = decodePropsJson(propsJson, &error);
        if (!decoded) {
            CREACT_LOG_WARN("Layout::applyProps parse failed: %s", error.c_str());

            return;
        }

        applyDecoded(*impl_, node, decoded->props, decoded->hasClassNames ? &decoded->classNames : nullptr);
    }

    void Layout::applyPropsDecoded(PrimitiveNode *node, const PropMap &props,
                                   const std::vector<std::string> *classNames) {
        if (!node) return;

        applyDecoded(*impl_, node, props, classNames);
    }
}
