#include "input/router/context.h"

#include "core/steady_clock.h"
#include "input/hit_test.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr double kDefaultDoubleClickMs = 500.0;
        constexpr float kDefaultDoubleClickDistancePx = 4.0f;
        constexpr float kDefaultTouchSlopPx = 8.0f;
        constexpr double kDefaultLongPressMs = 500.0;

        template<typename T>
        T positiveOr(T value, T fallback) {
            return value > 0 ? value : fallback;
        }
    }

    std::vector<PrimitiveNode *> ancestryOf(PrimitiveNode *leaf) {
        std::vector<PrimitiveNode *> chain;
        for (PrimitiveNode *n = leaf; n; n = n->parent) chain.push_back(n);

        return chain;
    }

    bool pathContains(const NodePath &path, const PrimitiveNode *node) {
        return std::find(path.begin(), path.end(), node) != path.end();
    }

    bool RouterContext::alive(const PrimitiveNode *node) const {
        return node && std::find(destroyed_.begin(), destroyed_.end(), node) == destroyed_.end();
    }

    PrimitiveNode *RouterContext::hitAt(float x, float y) {
        HitBoundsCache *bounds = hitSinceRenew_ ? &hitBounds_ : nullptr;
        hitSinceRenew_ = true;

        return hitTest(root, x, y, bounds);
    }

    void RouterContext::renewGeometry() {
        hitBounds_.clear();
        hitSinceRenew_ = false;
        ++geometryGeneration_;
    }

    bool RouterContext::attached(const PrimitiveNode *node) const {
        const PrimitiveNode *top = node;
        while (top && top->parent) top = top->parent;

        return top && top == root;
    }

    bool RouterContext::dispatch(PrimitiveNode *node, std::string_view json) {
        if (!alive(node) || !runtime_) return false;

        return runtime_->dispatchInputEvent(node->handle, json).stopped;
    }

    bool RouterContext::wantsEvent(std::string_view type) const {
        return runtime_ && runtime_->wantsInputEvent(type);
    }

    NodePath RouterContext::pathOf(PrimitiveNode *leaf) const {
        NodePath path;
        fillPath(path, leaf, nullptr);

        return path;
    }

    void RouterContext::fillPath(NodePath &path, PrimitiveNode *leaf, const NodePath *exclude) const {
        path.clear();
        for (PrimitiveNode *n = leaf; n; n = n->parent) {
            if (!alive(n)) break;

            if (n != leaf && exclude && pathContains(*exclude, n)) continue;

            path.push_back(n);
        }
    }

    InputDispatchResult RouterContext::propagate(PrimitiveNode *target, const PathJson &json, const NodePath *exclude) {
        if (!alive(target) || !runtime_) return {};

        fillPath(pathScratch_, target, exclude);

        return runtime_->dispatchInputEvent(target->handle, json.render(pathScratch_));
    }

    double RouterContext::doubleClickMs() const {
        return positiveOr(conventions ? double(conventions->doubleClickMs) : 0.0, kDefaultDoubleClickMs);
    }

    float RouterContext::doubleClickDistance() const {
        return positiveOr(conventions ? conventions->doubleClickDistancePx : 0.0f, kDefaultDoubleClickDistancePx);
    }

    float RouterContext::touchSlop() const {
        return positiveOr(conventions ? conventions->touchSlopPx : 0.0f, kDefaultTouchSlopPx);
    }

    double RouterContext::longPressMs() const {
        return positiveOr(conventions ? double(conventions->longPressMs) : 0.0, kDefaultLongPressMs);
    }

    double RouterContext::nowMs() const {
        return runtime_ ? runtime_->nowMs() : steadyClockMs();
    }

    double RouterContext::eventTimeMs(uint64_t timestampNs) {
        if (timestampNs == 0) return nowMs();

        const double shell = double(timestampNs) / 1.0e6;
        if (!hasShellClockOffset_) {
            shellClockOffsetMs_ = nowMs() - shell;
            hasShellClockOffset_ = true;
        }

        return shell + shellClockOffsetMs_;
    }

    void RouterContext::noteDestroyed(PrimitiveNode *node) {
        if (depth_ > 0) destroyed_.push_back(node);
    }

    void RouterContext::noteCreated(const PrimitiveNode *node) {
        std::erase(destroyed_, node);
    }

    void RouterContext::leaveDispatch() {
        if (--depth_ == 0) destroyed_.clear();
    }
}
