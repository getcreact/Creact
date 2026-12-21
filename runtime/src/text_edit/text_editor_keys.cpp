#include "text_edit/text_editor.h"

#include "creact/creact_event.h"
#include "input/command_modifiers.h"
#include "text_edit/field_layout.h"

namespace creact::text_edit {
    namespace {
        bool only(uint16_t mods, uint16_t want) {
            return (mods & kCommandModifiers) == want;
        }
    }

    EditOutcome TextEditor::key(std::string_view key, uint16_t modifiers) {
        return keymap_ == Keymap::Mac ? macKey(key, modifiers) : standardKey(key, modifiers);
    }

    EditOutcome TextEditor::standardKey(std::string_view k, uint16_t mods) {
        const bool shift = (mods & CREACT_KMOD_SHIFT) != 0;
        if (only(mods, CREACT_KMOD_CTRL)) return standardControlKey(k, shift);

        if (!only(mods, 0)) return {};

        if (shift && k == "Insert") return requestPaste();
        if (shift && k == "Delete") return requestCut();

        return unmodifiedKey(k, shift);
    }

    EditOutcome TextEditor::standardControlKey(std::string_view k, bool shift) {
        if (k == "A" && !shift) return selectAll();
        if (k == "Z") return shift ? redo() : undo();
        if (k == "Y" && !shift) return redo();
        if ((k == "C" || k == "Insert") && !shift) return copySelection();
        if (k == "X" && !shift) return requestCut();
        if (k == "V" && !shift) return requestPaste();
        if (k == "Left") return moveHorizontally(Direction::Backward, shift, Unit::Word);
        if (k == "Right") return moveHorizontally(Direction::Forward, shift, Unit::Word);
        if (k == "Home") return moveToTextEdge(Direction::Backward, shift);
        if (k == "End") return moveToTextEdge(Direction::Forward, shift);
        if (k == "Backspace") return erase(Direction::Backward, Unit::Word);
        if (k == "Delete") return erase(Direction::Forward, Unit::Word);

        return {};
    }

    EditOutcome TextEditor::macKey(std::string_view k, uint16_t mods) {
        const bool shift = (mods & CREACT_KMOD_SHIFT) != 0;
        if (only(mods, CREACT_KMOD_META)) return macCommandKey(k, shift);

        if (only(mods, CREACT_KMOD_ALT)) return macOptionKey(k, shift);

        if (only(mods, CREACT_KMOD_CTRL)) return macControlKey(k, shift);

        if (!only(mods, 0)) return {};

        if (!isMultiline(node_) && k == "Up") return moveToTextEdge(Direction::Backward, shift);
        if (!isMultiline(node_) && k == "Down") return moveToTextEdge(Direction::Forward, shift);

        return unmodifiedKey(k, shift);
    }

    EditOutcome TextEditor::macCommandKey(std::string_view k, bool shift) {
        if (k == "A" && !shift) return selectAll();
        if (k == "Z") return shift ? redo() : undo();
        if (k == "C" && !shift) return copySelection();
        if (k == "X" && !shift) return requestCut();
        if (k == "V" && !shift) return requestPaste();
        if (k == "Left") return moveToLineEdge(Direction::Backward, shift);
        if (k == "Right") return moveToLineEdge(Direction::Forward, shift);
        if (k == "Up") return moveToTextEdge(Direction::Backward, shift);
        if (k == "Down") return moveToTextEdge(Direction::Forward, shift);
        if (k == "Backspace") return erase(Direction::Backward, Unit::Line);
        if (k == "Delete") return erase(Direction::Forward, Unit::Line);

        return {};
    }

    EditOutcome TextEditor::macOptionKey(std::string_view k, bool shift) {
        if (k == "Left") return moveHorizontally(Direction::Backward, shift, Unit::Word);
        if (k == "Right") return moveHorizontally(Direction::Forward, shift, Unit::Word);
        if (k == "Backspace") return erase(Direction::Backward, Unit::Word);
        if (k == "Delete") return erase(Direction::Forward, Unit::Word);

        return {};
    }

    EditOutcome TextEditor::macControlKey(std::string_view k, bool shift) {
        if (k == "A") return moveToLineEdge(Direction::Backward, shift);
        if (k == "E") return moveToLineEdge(Direction::Forward, shift);

        return {};
    }

    EditOutcome TextEditor::unmodifiedKey(std::string_view k, bool shift) {
        if (k == "Left") return moveHorizontally(Direction::Backward, shift, Unit::Char);
        if (k == "Right") return moveHorizontally(Direction::Forward, shift, Unit::Char);
        if (k == "Home") return moveToLineEdge(Direction::Backward, shift);
        if (k == "End") return moveToLineEdge(Direction::Forward, shift);
        if (k == "Backspace") return erase(Direction::Backward, Unit::Char);
        if (k == "Delete" && !shift) return erase(Direction::Forward, Unit::Char);

        if (!isMultiline(node_)) return {};

        if (k == "Up") return moveVertically(-1, shift);
        if (k == "Down") return moveVertically(1, shift);
        if (k == "Page Up") return moveVertically(-visibleRows(), shift);
        if (k == "Page Down") return moveVertically(visibleRows(), shift);

        if (k == "Return" || k == "Keypad Enter") return insert("\n", EditKind::Typing);

        return {};
    }
}
