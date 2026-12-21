#include "input/router/pointer_fields.h"

#include "input/router/pointer_state.h"

#include <algorithm>

namespace creact {
    namespace {
        float touchPressure(const PointerSample &p) {
            if (p.pressure >= 0.0f) return p.pressure;

            return p.buttons ? 1.0f : 0.0f;
        }

        float mousePressure(const PointerSample &p) {
            return p.buttons ? 0.5f : 0.0f;
        }
    }

    PointerFields pointerFieldsOf(const PointerSample &p) {
        PointerFields f;
        f.x = p.x;
        f.y = p.y;
        f.button = p.button;
        f.buttons = p.buttons;
        f.pointerId = p.id;
        f.kind = p.touch ? PointerKind::Touch : PointerKind::Mouse;
        f.modifiers = p.modifiers;
        f.timeMs = p.timeMs;
        f.pressure = p.touch ? touchPressure(p) : mousePressure(p);

        return f;
    }

    PointerFields pressFieldsOf(const PointerSample &p, bool down) {
        PointerFields f = pointerFieldsOf(p);
        if (down && f.buttons == 0) f.buttons = buttonBit(p.button);

        if (down && f.kind == PointerKind::Mouse) f.pressure = 0.5f;

        f.detail = std::max(p.clicks, 1);

        return f;
    }
}
