#include "input/router/pointer_capture.h"

#include "input/router/context.h"
#include "input/router/pointer_fields.h"

#include <utility>

namespace creact {
    PrimitiveNode *PointerCapture::target() const {
        return ctx_.alive(node_) ? node_ : nullptr;
    }

    bool PointerCapture::set(PrimitiveNode *node, const PointerSample &p) {
        if (node_ == node && pointerId_ == p.id) return true;

        PrimitiveNode *previous = std::exchange(node_, node);
        pointerId_ = p.id;
        if (ctx_.alive(previous)) queue("lostPointerCapture", previous, p);

        queue("gotPointerCapture", node, p);

        return true;
    }

    bool PointerCapture::release(PrimitiveNode *node, const PointerSample &p) {
        if (!node_ || node_ != node || pointerId_ != p.id) return false;

        node_ = nullptr;
        queue("lostPointerCapture", node, p);

        return true;
    }

    void PointerCapture::releaseImplicit(const PointerSample &p) {
        PrimitiveNode *node = std::exchange(node_, nullptr);
        if (ctx_.alive(node)) queue("lostPointerCapture", node, p);

        flush();
    }

    void PointerCapture::flush() {
        for (const PendingEvent &e: std::exchange(pending_, {})) {
            if (ctx_.alive(e.node) && ctx_.attached(e.node)) ctx_.propagate(e.node, pointerJson(e.type, e.fields));
        }
    }

    void PointerCapture::forget(const PrimitiveNode *node) {
        if (node_ == node) node_ = nullptr;

        for (PendingEvent &e: pending_) {
            if (e.node == node) e.node = nullptr;
        }
    }

    void PointerCapture::releaseDetached() {
        if (node_ && !ctx_.attached(node_)) node_ = nullptr;
    }

    void PointerCapture::queue(const char *type, PrimitiveNode *node, const PointerSample &p) {
        pending_.push_back(PendingEvent{type, node, pointerFieldsOf(p)});
    }
}
