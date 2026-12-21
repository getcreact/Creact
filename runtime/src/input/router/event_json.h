#ifndef CREACT_INPUT_ROUTER_EVENT_JSON_H
#define CREACT_INPUT_ROUTER_EVENT_JSON_H

#include "input/router/event_fields.h"
#include "input/router/wheel_delta_mode.h"
#include "text_edit/text_editor.h"

#include <cstdint>
#include <string>
#include <utility>
#include <variant>

namespace creact {
    struct PrimitiveNode;

    struct PointerJson {
        const char *type;
        float x;
        float y;
        float localX;
        float localY;
        float width;
        float height;
        int button;
    };

    std::string pointerEventJson(const PointerJson &p);

    struct PointerEvent {
        const char *type;
        PointerFields fields;
    };

    struct WheelEvent {
        PointerFields fields;
        float deltaX;
        float deltaY;
        WheelDeltaMode deltaMode;
    };

    struct FocusEvent {
        const char *type;
        text_edit::FocusCause cause;
        int32_t relatedHandle;
        bool focusVisible;
    };

    struct TextEvent {
        const char *type;
        std::string text;
    };

    struct CompositionEvent {
        std::string text;
        int32_t start;
        int32_t length;
    };

    struct ScrollEvent {
        float scrollLeft;
        float scrollTop;
    };

    struct ChangeEvent {
        std::string value;
        int32_t selectionStart;
        int32_t selectionEnd;
    };

    struct SelectEvent {
        int32_t selectionStart;
        int32_t selectionEnd;
    };

    class PathJson {
    public:
        using Event = std::variant<PointerEvent, WheelEvent, KeyFields, FocusEvent, TextEvent, CompositionEvent,
                                   ScrollEvent, ChangeEvent, SelectEvent>;

        explicit PathJson(Event event) : event_(std::move(event)) {}

        std::string render(const NodePath &path) const;

    private:
        Event event_;
    };

    PathJson pointerJson(const char *type, const PointerFields &f);

    PathJson wheelJson(const PointerFields &f, float deltaX, float deltaY, WheelDeltaMode deltaMode);

    PathJson keyJson(const KeyFields &k);

    PathJson focusJson(const char *type, text_edit::FocusCause cause, const PrimitiveNode *related, bool focusVisible);

    PathJson textJson(const char *type, std::string text);

    PathJson compositionJson(std::string text, int32_t startByte, int32_t lengthBytes);

    PathJson scrollJson(float scrollLeft, float scrollTop);

    PathJson changeJson(std::string value, int32_t selectionStart, int32_t selectionEnd);

    PathJson selectJson(int32_t selectionStart, int32_t selectionEnd);
}

#endif
