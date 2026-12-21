#include "input/router/hover.h"

#include "input/node_coordinates.h"
#include "input/router/context.h"
#include "input/router/event_json.h"

#include <utility>

namespace creact {
    void HoverTracker::moveTo(PrimitiveNode *hit, float x, float y) {
        lastX_ = x;
        lastY_ = y;
        const std::vector<PrimitiveNode *> next = ancestryOf(hit);
        if (next == path_) return;

        ctx_.visualDirty = true;
        const std::vector<PrimitiveNode *> previous = std::exchange(path_, next);
        PrimitiveNode *oldLeaf = previous.empty() ? nullptr : previous.front();
        PrimitiveNode *newLeaf = next.empty() ? nullptr : next.front();
        if (oldLeaf != newLeaf) emitOverOut("pointerOut", oldLeaf, newLeaf, x, y);

        for (PrimitiveNode *n: previous) {
            if (!pathContains(next, n)) emitLeave(n, x, y);
        }

        if (oldLeaf != newLeaf) emitOverOut("pointerOver", newLeaf, oldLeaf, x, y);

        for (auto it = next.rbegin(); it != next.rend(); ++it) {
            if (!pathContains(previous, *it)) emitEnter(*it, x, y);
        }
    }

    void HoverTracker::forget(const PrimitiveNode *node) {
        std::erase(path_, node);
    }

    void HoverTracker::releaseDetached() {
        std::vector<PrimitiveNode *> detached;
        for (PrimitiveNode *n: path_) {
            if (!ctx_.attached(n)) detached.push_back(n);
        }

        if (detached.empty()) return;

        std::erase_if(path_, [this](const PrimitiveNode *n) { return !ctx_.attached(n); });
        ctx_.visualDirty = true;
        ctx_.hoverDirty = true;
        for (PrimitiveNode *n: detached) emitLeave(n, lastX_, lastY_);
    }

    void HoverTracker::emitOverOut(const char *type, PrimitiveNode *node, PrimitiveNode *related, float x, float y) {
        if (!ctx_.alive(node) || !ctx_.attached(node)) return;

        PointerFields f;
        f.x = x;
        f.y = y;
        f.relatedTarget = ctx_.alive(related) ? related : nullptr;
        ctx_.propagate(node, pointerJson(type, f));
    }

    void HoverTracker::emitLeave(PrimitiveNode *node, float x, float y) {
        if (!ctx_.alive(node)) return;

        ctx_.dispatch(node, pointerEventJson({"pointerLeave", x, y, -1.0f, -1.0f, node->layout.w, node->layout.h, -1}));
    }

    void HoverTracker::emitEnter(PrimitiveNode *node, float x, float y) {
        if (!ctx_.alive(node)) return;

        const Point2D local = localPoint(node, Point2D{x, y});
        ctx_.dispatch(node,
                      pointerEventJson({"pointerEnter", x, y, local.x, local.y, node->layout.w, node->layout.h, -1}));
    }
}
