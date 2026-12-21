#ifndef CREACT_TESTS_UNIT_FIELD_AREA_FIXTURE_H
#define CREACT_TESTS_UNIT_FIELD_AREA_FIXTURE_H

#include "text_draw_fixtures.h"

#include "creact/creact_event.h"
#include "render/primitive_node.h"
#include "text_edit/field_layout.h"
#include "text_edit/text_editor.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace creact::test {
    struct TextArea {
        creact::PrimitiveNode n;
        HalfEmGlyphs glyphs;

        explicit TextArea(const std::string &value, float width = 80.0f, float height = 160.0f) {
            n.type = creact::PrimitiveType::TextInput;
            n.layout.w = width;
            n.layout.h = height;
            n.paint.fontSize = 16.0f;
            n.editInput().multiline = true;
            n.paint.textValue = value;
        }

        creact::text_edit::TextEditor editor() {
            return creact::text_edit::TextEditor(n, &glyphs, creact::text_edit::Keymap::Standard);
        }

        creact::text_edit::EditOutcome key(const char *name, uint16_t mods = CREACT_KMOD_NONE) {
            return editor().key(name, mods);
        }

        creact::text_edit::EditOutcome click(float x, float y) { return editor().pointerDown(x, y, false, 1); }

        void caret(size_t at, bool upstream = false) {
            n.editInput().edit.anchor = n.editInput().edit.focus = at;
            n.editInput().edit.upstream = upstream;
        }

        size_t focus() const { return n.input().edit.focus; }

        size_t caretLine() {
            const creact::text_edit::FieldLayout layout(n, &glyphs);

            return layout.caretLine(n.editInput().edit);
        }

        float caretX() {
            const creact::text_edit::FieldLayout layout(n, &glyphs);

            return layout.caretLocalX(n.editInput().edit);
        }
    };
}

#endif
