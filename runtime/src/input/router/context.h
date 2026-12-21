#ifndef CREACT_INPUT_ROUTER_CONTEXT_H
#define CREACT_INPUT_ROUTER_CONTEXT_H

#include "engine/js_runtime.h"
#include "input/hit_bounds.h"
#include "input/router/event_json.h"
#include "render/primitive_node.h"

#include "creact/creact.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace creact {
    struct VirtualCursor {
        bool visible = false;
        float x = 0.0f;
        float y = 0.0f;
    };

    class RouterContext {
    public:
        explicit RouterContext(JSRuntime *runtime) : runtime_(runtime) {}

        PrimitiveNode *root = nullptr;
        VirtualCursor cursor;
        bool visualDirty = false;
        bool hoverDirty = false;
        const PlatformConventions *conventions = nullptr;

        PrimitiveNode *hitAt(float x, float y);

        uint64_t geometryGeneration() const { return geometryGeneration_; }

        void renewGeometry();

        bool alive(const PrimitiveNode *node) const;

        bool attached(const PrimitiveNode *node) const;

        bool dispatch(PrimitiveNode *node, std::string_view json);

        bool wantsEvent(std::string_view type) const;

        InputDispatchResult propagate(PrimitiveNode *target, const PathJson &json, const NodePath *exclude = nullptr);

        NodePath pathOf(PrimitiveNode *leaf) const;

        double doubleClickMs() const;

        float doubleClickDistance() const;

        float touchSlop() const;

        double longPressMs() const;

        double eventTimeMs(uint64_t timestampNs);

        double nowMs() const;

        double timeOrNow(double timeMs) const { return timeMs > 0.0 ? timeMs : nowMs(); }

        void noteDestroyed(PrimitiveNode *node);

        void noteCreated(const PrimitiveNode *node);

        void enterDispatch() { ++depth_; }

        void leaveDispatch();

    private:
        void fillPath(NodePath &path, PrimitiveNode *leaf, const NodePath *exclude) const;

        JSRuntime *runtime_;
        std::vector<const PrimitiveNode *> destroyed_;
        int depth_ = 0;
        double shellClockOffsetMs_ = 0.0;
        bool hasShellClockOffset_ = false;
        NodePath pathScratch_;
        HitBoundsCache hitBounds_;
        bool hitSinceRenew_ = false;
        uint64_t geometryGeneration_ = 1;
    };

    class DispatchScope {
    public:
        explicit DispatchScope(RouterContext &ctx) : ctx_(ctx) { ctx_.enterDispatch(); }

        ~DispatchScope() { ctx_.leaveDispatch(); }

        DispatchScope(const DispatchScope &) = delete;

        DispatchScope &operator=(const DispatchScope &) = delete;

    private:
        RouterContext &ctx_;
    };

    std::vector<PrimitiveNode *> ancestryOf(PrimitiveNode *leaf);

    bool pathContains(const NodePath &path, const PrimitiveNode *node);
}

#endif
