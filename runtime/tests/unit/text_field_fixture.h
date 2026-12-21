#ifndef CREACT_TESTS_UNIT_TEXT_FIELD_FIXTURE_H
#define CREACT_TESTS_UNIT_TEXT_FIELD_FIXTURE_H

#include "text_draw_fixtures.h"

#include "creact/creact_event.h"
#include "render/primitive_node.h"
#include "text_edit/field_layout.h"
#include "text_edit/text_editor.h"

#include <cstdint>
#include <string>

namespace creact::test {
    inline constexpr uint16_t kNone = CREACT_KMOD_NONE;
    inline constexpr uint16_t kShift = CREACT_KMOD_SHIFT;
    inline constexpr uint16_t kCtrl = CREACT_KMOD_CTRL;
    inline constexpr uint16_t kAlt = CREACT_KMOD_ALT;
    inline constexpr uint16_t kMeta = CREACT_KMOD_META;

    inline const std::string kGrin = "\xF0\x9F\x98\x80";

    struct TextField {
        using EditOutcome = creact::text_edit::EditOutcome;
        using TextEditor = creact::text_edit::TextEditor;

        creact::PrimitiveNode n;
        HalfEmGlyphs glyphs;
        creact::text_edit::Keymap keymap = creact::text_edit::Keymap::Standard;
        double now = 1000.0;

        explicit TextField(const std::string &value = "", float width = 200.0f, float height = 24.0f) {
            n.type = creact::PrimitiveType::TextInput;
            n.layout.w = width;
            n.layout.h = height;
            n.paint.fontSize = 16.0f;
            n.paint.textValue = value;
            n.editInput().edit.anchor = n.editInput().edit.focus = value.size();
        }

        TextField &multiline(float height = 160.0f) {
            n.editInput().multiline = true;
            n.layout.h = height;

            return *this;
        }

        TextEditor editor() {
            TextEditor e(n, &glyphs, keymap);
            e.setNow(now);

            return e;
        }

        EditOutcome key(const char *name, uint16_t mods = kNone) { return editor().key(name, mods); }

        EditOutcome type(const std::string &text) { return editor().type(text); }

        void typeEach(const std::string &text) {
            for (char c: text) {
                type(std::string(1, c));
                now += 50.0;
            }
        }

        EditOutcome undo() { return key("Z", kCtrl); }

        EditOutcome redo() { return key("Y", kCtrl); }

        void caret(size_t at) { select(at, at); }

        void select(size_t anchor, size_t focus) {
            n.editInput().edit.anchor = anchor;
            n.editInput().edit.focus = focus;
        }

        const std::string &value() const { return n.paint.textValue; }

        size_t anchor() const { return n.input().edit.anchor; }

        size_t focus() const { return n.input().edit.focus; }

        EditOutcome click(float x, float y = 12.0f, int clicks = 1, bool shift = false) {
            return editor().pointerDown(x, y, shift, clicks);
        }

        void setValueFromApp(const std::string &v) { creact::text_edit::setValueFromApp(n, v); }
    };
}

#endif
