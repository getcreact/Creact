#ifndef CREACT_LAYOUT_LAYOUT_H
#define CREACT_LAYOUT_LAYOUT_H

#include "layout/animation/motion_events.h"
#include "layout/layout_features.h"
#include "render/primitive_node.h"

#include "creact/creact.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class StyleTable;
    class KeyframeTable;
    class MeasureGlyphSource;

    class Layout {
    public:
        struct Impl;

        Layout();

        ~Layout();

        Layout(const Layout &) = delete;

        Layout &operator=(const Layout &) = delete;

        void setMeasureGlyphSource(MeasureGlyphSource *glyphs);

        void setStyleTable(StyleTable *table);

        void setKeyframeTable(KeyframeTable *table);

        bool tickAnimations(double nowMs);

        bool takeInheritanceDirty();

        std::vector<MotionDispatch> takeMotionEvents();

        bool hasMotionEvents() const;

        void setMotionDurationScale(double scale);

        bool tickScrollMomentum(float dt);

        void setConventions(const PlatformConventions *conventions);

        const PlatformConventions *conventions() const;

        void useBrowserLayout();

        void markDirty();

        bool isDirty() const;

        bool takeDirty();

        bool isGeometryStale() const;

        void attach(PrimitiveNode *node);

        void detach(PrimitiveNode *node);

        void applyProps(PrimitiveNode *node, std::string_view propsJson);

        void applyPropsDecoded(PrimitiveNode *node, const PropMap &props, const std::vector<std::string> *classNames);

        void appendChild(PrimitiveNode *parent, PrimitiveNode *child);

        void removeChild(PrimitiveNode *parent, PrimitiveNode *child);

        void insertBefore(PrimitiveNode *parent, PrimitiveNode *child, PrimitiveNode *before);

        void calculate(PrimitiveNode *root, float availableWidth, float availableHeight);

        void calculateIfStale(PrimitiveNode *root, float availableWidth, float availableHeight);

        void resolveInheritance(PrimitiveNode *root);

        const LayoutFeatures &features() const;

    private:
        std::unique_ptr<Impl> impl_;
    };
}

#endif
