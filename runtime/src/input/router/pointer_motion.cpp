#include "input/router/pointer.h"

#include "input/router/context.h"
#include "input/router/cursor.h"
#include "input/router/hover.h"
#include "input/router/pointer_fields.h"
#include "input/router/text_editing.h"

#include <utility>

namespace creact {
    void PointerRouter::moveTo(float x, float y, bool dispatchMove) {
        last_.x = x;
        last_.y = y;
        hasPointer_ = true;
        PrimitiveNode *hit = ctx_.hitAt(x, y);
        cursor_.showFor(hit);
        hover_.moveTo(hit, x, y);
        if (dispatchMove) sendMoves(x, y);
    }

    void PointerRouter::refreshHover(bool virtualCursorMoved) {
        if (ctx_.cursor.visible) {
            pendingMove_.reset();
            if (virtualCursorMoved || ctx_.hoverDirty) moveTo(ctx_.cursor.x, ctx_.cursor.y, virtualCursorMoved);
        } else if (pendingMove_) {
            flushPendingMove();
        } else if (ctx_.hoverDirty && hasPointer_) {
            moveTo(last_.x, last_.y, false);
        }

        ctx_.hoverDirty = false;
    }

    void PointerRouter::flushPendingMove() {
        if (const std::optional<PendingMove> move = std::exchange(pendingMove_, std::nullopt)) {
            moveTo(move->x, move->y, true);
        }
    }

    void PointerRouter::queueMove(const PointerSample &p) {
        last_.modifiers = p.modifiers;
        last_.buttons = p.buttons;
        last_.id = p.id;
        last_.touch = p.touch;
        pendingMove_ = PendingMove{p.x, p.y};
    }

    void PointerRouter::sendMoves(float x, float y) {
        if (active_) editing_.onPointerMove(active_, x, y);

        capture_.flush();
        const double timeMs = ctx_.nowMs();
        if (PrimitiveNode *captured = capture_.target()) {
            sendMove(captured, x, y, timeMs);

            return;
        }

        PrimitiveNode *hovered = hover_.leaf();
        const NodePath hoveredPath = active_ && active_ != hovered ? ctx_.pathOf(hovered) : NodePath{};
        if (hovered) sendMove(hovered, x, y, timeMs);

        if (active_ && active_ != hovered && !pathContains(hoveredPath, active_)) {
            sendMove(active_, x, y, timeMs, hovered ? &hoveredPath : nullptr);
        }
    }

    void PointerRouter::sendMove(PrimitiveNode *node, float x, float y, double timeMs, const NodePath *exclude) {
        if (!ctx_.alive(node)) return;

        PointerSample p = last_;
        p.x = x;
        p.y = y;
        p.timeMs = timeMs;
        PointerFields f = pointerFieldsOf(p);
        f.echo = exclude != nullptr;
        ctx_.propagate(node, pointerJson("pointerMove", f), exclude);
    }

    void PointerRouter::endTouchHover(const PointerSample &p) {
        hasPointer_ = false;
        hover_.clear(p.x, p.y);
    }
}
