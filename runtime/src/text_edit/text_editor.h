#ifndef CREACT_TEXT_EDIT_TEXT_EDITOR_H
#define CREACT_TEXT_EDIT_TEXT_EDITOR_H

#include "layout/text_metrics.h"
#include "render/primitive_node.h"
#include "text_edit/edit_history.h"
#include "text_edit/text_boundaries.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace creact::text_edit {
    enum class Keymap : uint8_t { Standard, Mac };

    Keymap hostKeymap();

    enum class FocusCause : uint8_t { Programmatic, Pointer, Traversal };

    struct EditOutcome {
        bool handled = false;
        bool valueChanged = false;
        bool selectionChanged = false;
        bool copy = false;
        bool cut = false;
        std::string copyText;
        bool paste = false;
    };

    class TextEditor {
    public:
        TextEditor(PrimitiveNode &node, MeasureGlyphSource *glyphs, Keymap keymap = hostKeymap());

        EditOutcome key(std::string_view key, uint16_t modifiers);

        EditOutcome type(std::string_view text, bool imeCommit = false);

        EditOutcome undo();

        EditOutcome redo();

        void setNow(double ms) { nowMs_ = ms; }

        EditOutcome paste(std::string_view text);

        EditOutcome cut();

        EditOutcome selectAll();

        EditOutcome pointerDown(float localX, float localY, bool extend, int clickCount);

        EditOutcome pointerDrag(float localX, float localY);

        void pointerUp();

        EditOutcome focusGained(FocusCause cause);

        bool editable() const;

    private:
        enum class Unit : uint8_t { Char, Word, Line };

        enum class Direction : uint8_t { Backward, Forward };

        static EditOutcome handled();

        EditOutcome standardKey(std::string_view key, uint16_t mods);

        EditOutcome standardControlKey(std::string_view key, bool shift);

        EditOutcome macKey(std::string_view key, uint16_t mods);

        EditOutcome macCommandKey(std::string_view key, bool shift);

        EditOutcome macOptionKey(std::string_view key, bool shift);

        EditOutcome macControlKey(std::string_view key, bool shift);

        EditOutcome unmodifiedKey(std::string_view key, bool shift);

        EditOutcome requestPaste() const;

        EditOutcome copySelection();

        EditOutcome requestCut();

        EditOutcome select(size_t anchor, size_t focus, bool upstream = false);

        EditOutcome selectKeepingColumn(size_t anchor, size_t focus, bool upstream);

        EditOutcome selectUnitAt(size_t hit, TextEditState::DragUnit unit);

        EditOutcome move(size_t to, bool extend);

        EditOutcome moveHorizontally(Direction direction, bool extend, Unit unit);

        EditOutcome moveToLineEdge(Direction direction, bool extend);

        EditOutcome moveToTextEdge(Direction direction, bool extend);

        EditOutcome moveVertically(int lines, bool extend);

        int visibleRows() const;

        EditOutcome erase(Direction direction, Unit unit);

        EditOutcome insert(const std::string &text, EditKind kind);

        EditOutcome replaceRange(size_t begin, size_t end, const std::string &text, EditKind kind);

        EditOutcome replaceSelection(const std::string &text, EditKind kind);

        EditOutcome applyStep(size_t at, size_t removedBytes, const std::string &text, size_t anchor, size_t focus);

        EditOutcome valueChanged(size_t anchor, size_t focus);

        std::string fitMaxLength(const std::string &text) const;

        size_t step(size_t from, Direction direction, Unit unit) const;

        ByteRange caretLineRange() const;

        ByteRange unitAt(size_t byte, TextEditState::DragUnit unit) const;

        double now() const;

        PrimitiveNode &node_;
        std::string &value_;
        TextEditState &state_;
        MeasureGlyphSource *glyphs_;
        Keymap keymap_;
        std::optional<double> nowMs_;
    };
}

#endif
