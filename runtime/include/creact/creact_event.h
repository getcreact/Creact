#ifndef CREACT_CREACT_EVENT_H
#define CREACT_CREACT_EVENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum creact_event_type {
    CREACT_EVENT_NONE = 0,

    CREACT_EVENT_POINTER_MOVE = 0x100,
    CREACT_EVENT_POINTER_DOWN = 0x101,
    CREACT_EVENT_POINTER_UP = 0x102,
    CREACT_EVENT_POINTER_ENTER = 0x103,
    CREACT_EVENT_POINTER_LEAVE = 0x104,
    CREACT_EVENT_SCROLL = 0x105,

    CREACT_EVENT_TOUCH_DOWN = 0x200,
    CREACT_EVENT_TOUCH_MOVE = 0x201,
    CREACT_EVENT_TOUCH_UP = 0x202,
    CREACT_EVENT_TOUCH_CANCEL = 0x203,

    CREACT_EVENT_KEY_DOWN = 0x300,
    CREACT_EVENT_KEY_UP = 0x301,
    CREACT_EVENT_TEXT_INPUT = 0x302,
    CREACT_EVENT_TEXT_EDITING = 0x303,
    CREACT_EVENT_TEXT_EDITING_DONE = 0x304,

    CREACT_EVENT_GAMEPAD_BUTTON_DOWN = 0x400,
    CREACT_EVENT_GAMEPAD_BUTTON_UP = 0x401,
    CREACT_EVENT_GAMEPAD_AXIS = 0x402,
    CREACT_EVENT_GAMEPAD_ADDED = 0x403,
    CREACT_EVENT_GAMEPAD_REMOVED = 0x404,

    CREACT_EVENT_WINDOW_RESIZED = 0x500,
    CREACT_EVENT_WINDOW_SCALE_CHANGED = 0x501,
    CREACT_EVENT_WINDOW_EXPOSED = 0x502,
    CREACT_EVENT_WINDOW_OCCLUDED = 0x503,
    CREACT_EVENT_WINDOW_FOCUS_GAINED = 0x504,
    CREACT_EVENT_WINDOW_FOCUS_LOST = 0x505,
    CREACT_EVENT_WINDOW_CLOSE_REQUESTED = 0x506,
    CREACT_EVENT_WINDOW_SAFE_AREA_CHANGED = 0x507,
    CREACT_EVENT_WINDOW_DISPLAY_CHANGED = 0x508,

    CREACT_EVENT_APP_FOREGROUND = 0x600,
    CREACT_EVENT_APP_BACKGROUND = 0x601,
    CREACT_EVENT_APP_WILL_SUSPEND = 0x602,
    CREACT_EVENT_APP_DID_RESUME = 0x603,
    CREACT_EVENT_APP_LOW_MEMORY = 0x604,
    CREACT_EVENT_APP_QUIT_REQUESTED = 0x605
} creact_event_type;

typedef enum creact_keymod {
    CREACT_KMOD_NONE = 0x0000,
    CREACT_KMOD_SHIFT = 0x0001,
    CREACT_KMOD_CTRL = 0x0002,
    CREACT_KMOD_ALT = 0x0004,
    CREACT_KMOD_META = 0x0008,
    CREACT_KMOD_CAPS = 0x0010,
    CREACT_KMOD_NUM = 0x0020,
    CREACT_KMOD_ALTGR = 0x0040
} creact_keymod;

typedef enum creact_pointer_button {
    CREACT_POINTER_BUTTON_NONE = -1,
    CREACT_POINTER_BUTTON_PRIMARY = 0,
    CREACT_POINTER_BUTTON_MIDDLE = 1,
    CREACT_POINTER_BUTTON_SECONDARY = 2,
    CREACT_POINTER_BUTTON_X1 = 3,
    CREACT_POINTER_BUTTON_X2 = 4
} creact_pointer_button;

typedef enum creact_gamepad_button {
    CREACT_GAMEPAD_BUTTON_INVALID = -1,
    CREACT_GAMEPAD_BUTTON_SOUTH = 0,
    CREACT_GAMEPAD_BUTTON_EAST = 1,
    CREACT_GAMEPAD_BUTTON_WEST = 2,
    CREACT_GAMEPAD_BUTTON_NORTH = 3,
    CREACT_GAMEPAD_BUTTON_BACK = 4,
    CREACT_GAMEPAD_BUTTON_GUIDE = 5,
    CREACT_GAMEPAD_BUTTON_START = 6,
    CREACT_GAMEPAD_BUTTON_LEFT_STICK = 7,
    CREACT_GAMEPAD_BUTTON_RIGHT_STICK = 8,
    CREACT_GAMEPAD_BUTTON_LEFT_SHOULDER = 9,
    CREACT_GAMEPAD_BUTTON_RIGHT_SHOULDER = 10,
    CREACT_GAMEPAD_BUTTON_DPAD_UP = 11,
    CREACT_GAMEPAD_BUTTON_DPAD_DOWN = 12,
    CREACT_GAMEPAD_BUTTON_DPAD_LEFT = 13,
    CREACT_GAMEPAD_BUTTON_DPAD_RIGHT = 14
} creact_gamepad_button;

typedef enum creact_gamepad_axis {
    CREACT_GAMEPAD_AXIS_INVALID = -1,
    CREACT_GAMEPAD_AXIS_LEFTX = 0,
    CREACT_GAMEPAD_AXIS_LEFTY = 1,
    CREACT_GAMEPAD_AXIS_RIGHTX = 2,
    CREACT_GAMEPAD_AXIS_RIGHTY = 3,
    CREACT_GAMEPAD_AXIS_LEFT_TRIGGER = 4,
    CREACT_GAMEPAD_AXIS_RIGHT_TRIGGER = 5
} creact_gamepad_axis;

typedef enum creact_cursor {
    CREACT_CURSOR_DEFAULT = 0,
    CREACT_CURSOR_POINTER = 1,
    CREACT_CURSOR_TEXT = 2,
    CREACT_CURSOR_CROSSHAIR = 3,
    CREACT_CURSOR_WAIT = 4,
    CREACT_CURSOR_PROGRESS = 5,
    CREACT_CURSOR_MOVE = 6,
    CREACT_CURSOR_NOT_ALLOWED = 7,
    CREACT_CURSOR_NS_RESIZE = 8,
    CREACT_CURSOR_EW_RESIZE = 9,
    CREACT_CURSOR_NESW_RESIZE = 10,
    CREACT_CURSOR_NWSE_RESIZE = 11,
    CREACT_CURSOR_N_RESIZE = 12,
    CREACT_CURSOR_E_RESIZE = 13,
    CREACT_CURSOR_S_RESIZE = 14,
    CREACT_CURSOR_W_RESIZE = 15,
    CREACT_CURSOR_NE_RESIZE = 16,
    CREACT_CURSOR_NW_RESIZE = 17,
    CREACT_CURSOR_SE_RESIZE = 18,
    CREACT_CURSOR_SW_RESIZE = 19,
    CREACT_CURSOR_COL_RESIZE = 20,
    CREACT_CURSOR_ROW_RESIZE = 21,
    CREACT_CURSOR_ALL_SCROLL = 22,
    CREACT_CURSOR_GRAB = 23,
    CREACT_CURSOR_GRABBING = 24,
    CREACT_CURSOR_HELP = 25,
    CREACT_CURSOR_ZOOM_IN = 26,
    CREACT_CURSOR_ZOOM_OUT = 27,
    CREACT_CURSOR_NONE = 28
} creact_cursor;

#define CREACT_EVENT_KEY_NAME_MAX 32
#define CREACT_EVENT_TEXT_MAX 256
#define CREACT_EVENT_SIZE 320

typedef struct creact_pointer_event {
    float x;
    float y;
    float dx;
    float dy;
    float pressure;
    int32_t button;
    uint32_t pointer_id;
    uint16_t modifiers;
    uint8_t is_touch;
    uint8_t _pad;
} creact_pointer_event;

typedef struct creact_scroll_event {
    float x;
    float y;
    float delta_x;
    float delta_y;
    uint16_t modifiers;
    uint8_t precise;
    uint8_t _pad;
} creact_scroll_event;

typedef struct creact_key_event {
    char key[CREACT_EVENT_KEY_NAME_MAX];
    char code[CREACT_EVENT_KEY_NAME_MAX];
    uint32_t keycode;
    uint32_t scancode;
    uint16_t modifiers;
    uint8_t repeat;
    uint8_t _pad;
} creact_key_event;

typedef struct creact_text_event {
    char text[CREACT_EVENT_TEXT_MAX];
    int32_t cursor;
    int32_t length;
} creact_text_event;

typedef struct creact_gamepad_event {
    uint32_t device_id;
    int32_t button;
    int32_t axis;
    int32_t value;
} creact_gamepad_event;

typedef struct creact_event {
    uint32_t type;
    uint32_t surface_id;
    uint64_t timestamp_ns;

    union {
        creact_pointer_event pointer;
        creact_scroll_event scroll;
        creact_key_event key;
        creact_text_event text;
        creact_gamepad_event gamepad;
        uint8_t _reserved[CREACT_EVENT_SIZE - 16];
    } data;
} creact_event;

typedef char creact_event_size_check[(sizeof(creact_event) == CREACT_EVENT_SIZE) ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
