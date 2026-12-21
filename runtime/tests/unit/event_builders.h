#ifndef CREACT_TESTS_UNIT_EVENT_BUILDERS_H
#define CREACT_TESTS_UNIT_EVENT_BUILDERS_H

#include "creact/creact_event.h"

#include <cstdint>
#include <cstring>

namespace creact::test {
    inline creact_event bareEvent(creact_event_type type) {
        creact_event e{};
        e.type = type;

        return e;
    }

    inline creact_event keyEvent(creact_event_type type, const char *name, uint16_t modifiers = CREACT_KMOD_NONE,
                                 const char *code = nullptr) {
        creact_event e = bareEvent(type);
        std::strncpy(e.data.key.key, name, sizeof(e.data.key.key) - 1);
        std::strncpy(e.data.key.code, code ? code : name, sizeof(e.data.key.code) - 1);
        e.data.key.modifiers = modifiers;

        return e;
    }

    inline creact_event textEvent(creact_event_type type, const char *text) {
        creact_event e = bareEvent(type);
        std::strncpy(e.data.text.text, text, sizeof(e.data.text.text) - 1);
        e.data.text.cursor = -1;
        e.data.text.length = -1;

        return e;
    }

    inline creact_event pointerAt(creact_event_type type, float x, float y, int button = CREACT_POINTER_BUTTON_PRIMARY,
                                  uint32_t pointerId = 0) {
        creact_event e = bareEvent(type);
        e.data.pointer.x = x;
        e.data.pointer.y = y;
        e.data.pointer.button = button;
        e.data.pointer.pointer_id = pointerId;

        return e;
    }

    inline creact_event pointerMove(float x, float y) {
        return pointerAt(CREACT_EVENT_POINTER_MOVE, x, y, CREACT_POINTER_BUTTON_NONE);
    }

    inline creact_event touchAt(creact_event_type type, float x, float y, uint32_t fingerId = 0) {
        creact_event e = pointerAt(type, x, y, CREACT_POINTER_BUTTON_PRIMARY, fingerId);
        e.data.pointer.is_touch = 1;

        return e;
    }

    inline creact_event gamepadButton(creact_event_type type, int button) {
        creact_event e = bareEvent(type);
        e.data.gamepad.button = button;
        e.data.gamepad.axis = CREACT_GAMEPAD_AXIS_INVALID;

        return e;
    }

    inline creact_event gamepadAxis(int axis, int value) {
        creact_event e = bareEvent(CREACT_EVENT_GAMEPAD_AXIS);
        e.data.gamepad.button = CREACT_GAMEPAD_BUTTON_INVALID;
        e.data.gamepad.axis = axis;
        e.data.gamepad.value = value;

        return e;
    }
}

#endif
