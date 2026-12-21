#include "input/router/pointer.h"

#include "input/router/context.h"
#include "input/router/focus.h"
#include "input/router/focus_order.h"
#include "input/router/hover.h"
#include "input/router/pointer_clicks.h"
#include "input/router/pointer_fields.h"
#include "input/router/pointer_state.h"
#include "input/router/text_editing.h"

#include <utility>

namespace creact {
    void PointerRouter::press(const PointerSample &sample) {
        PointerSample p = sample;
        p.timeMs = ctx_.timeOrNow(p.timeMs);

        flushPendingMove();
        focus_.notePointerInput();
        PrimitiveNode *hit = ctx_.hitAt(p.x, p.y);
        hover_.moveTo(hit, p.x, p.y);
        if (!ctx_.alive(hit)) return;

        if (active_ != hit) ctx_.visualDirty = true;

        active_ = hit;
        notePress(p);
        const uint64_t focusChangesBefore = focus_.changeCount();
        const bool prevented = ctx_.propagate(hit, pointerJson("pointerDown", pressFieldsOf(p, true))).defaultPrevented;
        if (!ctx_.alive(hit) || prevented) return;

        if (focus_.changeCount() == focusChangesBefore) focus_.set(focusTargetFor(hit), text_edit::FocusCause::Pointer);

        if (ctx_.alive(hit) && focus_.node() == hit) editing_.onPointerDown(hit, p);
    }

    bool PointerRouter::release(const PointerSample &p, bool sendsClicks) {
        flushPendingMove();
        capture_.flush();
        PrimitiveNode *hit = ctx_.hitAt(p.x, p.y);
        PrimitiveNode *pressed = std::exchange(active_, nullptr);
        if (pressed) ctx_.visualDirty = true;

        editing_.onPointerUp();
        last_.modifiers = p.modifiers;
        last_.buttons = p.buttons;
        PrimitiveNode *captured = capture_.target();
        PrimitiveNode *target = captured ? captured : pressed ? pressed : hit;
        if (target) ctx_.propagate(target, pointerJson("pointerUp", pressFieldsOf(p, false)));

        if (sendsClicks) {
            PrimitiveNode *clickTarget = captured && pressed ? captured : sharedAncestor(ctx_, pressed, hit);
            if (ctx_.alive(clickTarget)) sendClicks(ctx_, clickTarget, p);
        }

        capture_.releaseImplicit(p);

        return pressed != nullptr;
    }

    void PointerRouter::notePress(const PointerSample &p) {
        activePointerId_ = p.id;
        activeIsTouch_ = p.touch;
        last_.id = p.id;
        last_.touch = p.touch;
        last_.modifiers = p.modifiers;
        last_.buttons = p.buttons ? p.buttons : buttonBit(p.button);
    }
}
