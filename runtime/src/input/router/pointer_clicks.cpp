#include "input/router/pointer_clicks.h"

#include "input/router/context.h"
#include "input/router/focus_order.h"
#include "input/router/pointer_fields.h"
#include "input/router/pointer_state.h"

#include "creact/creact_event.h"

namespace creact {
    namespace {
        void sendPrimaryClicks(RouterContext &ctx, PrimitiveNode *target, const PointerFields &f) {
            ctx.propagate(target, pointerJson("click", f));
            if (f.detail == 2 && ctx.alive(target)) ctx.propagate(target, pointerJson("doubleClick", f));
        }

        void sendAuxClicks(RouterContext &ctx, PrimitiveNode *target, const PointerFields &f) {
            if (f.button == CREACT_POINTER_BUTTON_SECONDARY) ctx.propagate(target, pointerJson("contextMenu", f));

            if (ctx.alive(target)) ctx.propagate(target, pointerJson("auxClick", f));
        }
    }

    PrimitiveNode *sharedAncestor(const RouterContext &ctx, PrimitiveNode *pressed, PrimitiveNode *hit) {
        if (!ctx.alive(pressed) || !ctx.alive(hit)) return nullptr;

        const NodePath hitPath = ctx.pathOf(hit);
        for (PrimitiveNode *n = pressed; ctx.alive(n); n = n->parent) {
            if (pathContains(hitPath, n)) return n;
        }

        return nullptr;
    }

    void sendClicks(RouterContext &ctx, PrimitiveNode *target, const PointerSample &p) {
        if (isDisabledInChain(target)) return;

        const PointerFields f = pressFieldsOf(p, false);
        if (p.button == CREACT_POINTER_BUTTON_PRIMARY) sendPrimaryClicks(ctx, target, f);
        else sendAuxClicks(ctx, target, f);
    }

    void sendLongPressMenu(RouterContext &ctx, PrimitiveNode *target, const PointerSample &p) {
        PointerSample press = p;
        press.touch = true;
        press.button = CREACT_POINTER_BUTTON_PRIMARY;
        press.buttons = buttonBit(CREACT_POINTER_BUTTON_PRIMARY);
        PointerFields f = pointerFieldsOf(press);
        f.detail = 1;
        ctx.propagate(target, pointerJson("contextMenu", f));
    }
}
