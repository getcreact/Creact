#ifndef CREACT_LAYOUT_LAYOUT_IMPL_H
#define CREACT_LAYOUT_LAYOUT_IMPL_H

#include "layout/animation/motion_events.h"
#include "layout/inheritance.h"
#include "layout/layout_context.h"
#include "layout/layout.h"
#include "layout/yoga/mixed_lengths.h"

#include <yoga/Yoga.h>

#include <memory>
#include <vector>

namespace creact {
    struct Layout::Impl {
        StyleTable *styleTable = nullptr;
        KeyframeTable *keyframeTable = nullptr;
        std::vector<PrimitiveNode *> activeAnimators;
        std::vector<PrimitiveNode *> scrollContainers;
        std::vector<PrimitiveNode *> mixedLengthNodes;
        std::vector<PrimitiveNode *> percentHeightNodes;
        bool dirty = true;
        bool geometryStale = true;
        MotionEventQueue motionEvents;
        bool inheritanceDirty = false;
        bool inheritanceStaleEverywhere = true;
        double motionDurationScale = 1.0;
        const PlatformConventions *conventions = nullptr;
        PlatformStyle resolvedPlatform;
        bool placementStale = true;
        LayoutContext context;
        std::unique_ptr<YGConfig, decltype(&YGConfigFree)> yogaConfig{YGConfigNew(), &YGConfigFree};

        Color platformAccent() const {
            return conventions && conventions->accentRgba != 0 ? Color::fromHex(conventions->accentRgba)
                                                               : kDefaultAccent;
        }

        float platformTextScale() const {
            return conventions && conventions->textScale > 0.0f ? conventions->textScale : 1.0f;
        }

        FocusRing platformFocusRing() const {
            if (!conventions) return FocusRing::StandardLight;

            if (conventions->focusRing == CREACT_FOCUS_RING_MAC) return FocusRing::Mac;

            return conventions->colorScheme == CREACT_COLOR_SCHEME_DARK ? FocusRing::StandardDark
                                                                        : FocusRing::StandardLight;
        }

        PlatformStyle platformStyle() const {
            return PlatformStyle{platformAccent(), platformTextScale(), platformFocusRing()};
        }

        void markGeometryStale() {
            dirty = true;
            geometryStale = true;
        }
    };

    void trackLayoutFeatures(Layout::Impl &impl, PrimitiveNode *node, const LayoutFeatures &before);

    void forgetLayoutFeatures(Layout::Impl &impl, PrimitiveNode *node);
}

#endif
