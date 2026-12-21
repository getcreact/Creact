#include "input/router/event_json.h"

#include "core/json_write.h"
#include "core/utf8.h"
#include "input/node_coordinates.h"
#include "input/router/event_json_path.h"
#include "render/primitive_node.h"

#include <utility>

namespace creact {
    namespace {
        constexpr int kPressureDecimals = 3;

        JsonObject eventJson(const char *type) {
            JsonObject json;
            json.string("type", type);

            return json;
        }

        const char *pointerTypeName(PointerKind kind) {
            switch (kind) {
                case PointerKind::Mouse: return "mouse";
                case PointerKind::Touch: return "touch";
                case PointerKind::None: return "";
            }

            return "";
        }

        const char *causeName(text_edit::FocusCause cause) {
            switch (cause) {
                case text_edit::FocusCause::Traversal: return "keyboard";
                case text_edit::FocusCause::Pointer: return "pointer";
                case text_edit::FocusCause::Programmatic: return "programmatic";
            }

            return "programmatic";
        }

        JsonObject pointerHead(const char *type, const PointerFields &f, const PrimitiveNode *target) {
            JsonObject json = eventJson(type);
            const Point2D local = localPoint(target, Point2D{f.x, f.y});
            json.fixed("x", f.x, kPointerDecimals);
            json.fixed("y", f.y, kPointerDecimals);
            json.fixed("localX", local.x, kPointerDecimals);
            json.fixed("localY", local.y, kPointerDecimals);
            json.fixed("tw", target->layout.w, kPointerDecimals);
            json.fixed("th", target->layout.h, kPointerDecimals);
            json.integer("button", f.button);
            json.integer("buttons", int32_t(f.buttons));
            if (f.detail >= 0) json.integer("detail", f.detail);

            json.integer("pointerId", int32_t(f.pointerId));
            json.string("pointerType", pointerTypeName(f.kind));
            json.fixed("pressure", f.pressure, kPressureDecimals);
            json.integer("mods", f.modifiers);
            if (f.relatedTarget) json.integer("relatedTarget", int32_t(f.relatedTarget->handle));

            if (f.echo) json.boolean("echo", true);

            return json;
        }

        std::string eventBody(const PointerEvent &e, const NodePath &path) {
            return withPointerPath(pointerHead(e.type, e.fields, path.front()), e.fields, path);
        }

        std::string eventBody(const WheelEvent &e, const NodePath &path) {
            JsonObject json = pointerHead("wheel", e.fields, path.front());
            json.fixed("deltaX", e.deltaX, kPointerDecimals);
            json.fixed("deltaY", e.deltaY, kPointerDecimals);
            json.integer("deltaMode", static_cast<int>(e.deltaMode));

            return withPointerPath(json, e.fields, path);
        }

        std::string eventBody(const KeyFields &k, const NodePath &path) {
            JsonObject json = eventJson(k.down ? "keyDown" : "keyUp");
            json.string("key", k.key);
            json.string("code", k.code);
            json.string("legacyKey", k.legacyKey ? k.legacyKey : "");
            json.string("legacyCode", k.legacyCode ? k.legacyCode : "");
            json.integer("mods", k.modifiers);
            json.boolean("repeat", k.repeat);

            return withPath(json, path, k.timeMs);
        }

        std::string eventBody(const FocusEvent &e, const NodePath &path) {
            JsonObject json = eventJson(e.type);
            json.string("cause", causeName(e.cause));
            json.integer("relatedTarget", e.relatedHandle);
            json.boolean("focusVisible", e.focusVisible);

            return withPath(json, path);
        }

        std::string eventBody(const TextEvent &e, const NodePath &path) {
            JsonObject json = eventJson(e.type);
            json.verbatimString("text", e.text);

            return withPath(json, path);
        }

        std::string eventBody(const CompositionEvent &e, const NodePath &path) {
            JsonObject json = eventJson("compositionUpdate");
            json.string("text", e.text);
            json.integer("start", e.start);
            json.integer("length", e.length);

            return withPath(json, path);
        }

        std::string eventBody(const ScrollEvent &e, const NodePath &path) {
            JsonObject json = eventJson("scroll");
            json.fixed("scrollLeft", e.scrollLeft, kPointerDecimals);
            json.fixed("scrollTop", e.scrollTop, kPointerDecimals);

            return withPath(json, path);
        }

        std::string eventBody(const ChangeEvent &e, const NodePath &path) {
            JsonObject json = eventJson("change");
            json.verbatimString("value", e.value);
            json.integer("selectionStart", e.selectionStart);
            json.integer("selectionEnd", e.selectionEnd);

            return withPath(json, path);
        }

        std::string eventBody(const SelectEvent &e, const NodePath &path) {
            JsonObject json = eventJson("select");
            json.integer("selectionStart", e.selectionStart);
            json.integer("selectionEnd", e.selectionEnd);

            return withPath(json, path);
        }
    }

    std::string pointerEventJson(const PointerJson &p) {
        JsonObject json = eventJson(p.type);
        json.fixed("x", p.x, kPointerDecimals);
        json.fixed("y", p.y, kPointerDecimals);
        json.fixed("localX", p.localX, kPointerDecimals);
        json.fixed("localY", p.localY, kPointerDecimals);
        json.fixed("tw", p.width, kPointerDecimals);
        json.fixed("th", p.height, kPointerDecimals);
        if (p.button >= 0) json.integer("button", p.button);

        return json.str();
    }

    PathJson pointerJson(const char *type, const PointerFields &f) {
        return PathJson(PointerEvent{type, f});
    }

    PathJson wheelJson(const PointerFields &f, float deltaX, float deltaY, WheelDeltaMode deltaMode) {
        return PathJson(WheelEvent{f, deltaX, deltaY, deltaMode});
    }

    PathJson keyJson(const KeyFields &k) {
        return PathJson(k);
    }

    PathJson focusJson(const char *type, text_edit::FocusCause cause, const PrimitiveNode *related, bool focusVisible) {
        return PathJson(FocusEvent{type, cause, related ? int32_t(related->handle) : 0, focusVisible});
    }

    PathJson textJson(const char *type, std::string text) {
        return PathJson(TextEvent{type, std::move(text)});
    }

    PathJson compositionJson(std::string text, int32_t startByte, int32_t lengthBytes) {
        const int32_t start = startByte < 0 ? -1 : utf16UnitsBefore(text.c_str(), startByte);
        const int32_t length = startByte < 0 || lengthBytes < 0
                                   ? -1
                                   : utf16UnitsBefore(text.c_str(), startByte + lengthBytes) - start;

        return PathJson(CompositionEvent{std::move(text), start, length});
    }

    PathJson scrollJson(float scrollLeft, float scrollTop) {
        return PathJson(ScrollEvent{scrollLeft, scrollTop});
    }

    PathJson changeJson(std::string value, int32_t selectionStart, int32_t selectionEnd) {
        return PathJson(ChangeEvent{std::move(value), selectionStart, selectionEnd});
    }

    PathJson selectJson(int32_t selectionStart, int32_t selectionEnd) {
        return PathJson(SelectEvent{selectionStart, selectionEnd});
    }

    std::string PathJson::render(const NodePath &path) const {
        return std::visit([&path](const auto &event) { return eventBody(event, path); }, event_);
    }
}
