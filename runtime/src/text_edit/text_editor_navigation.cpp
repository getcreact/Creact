#include "text_edit/text_editor.h"

#include "text_edit/field_layout.h"
#include "text_edit/word_boundaries.h"

#include <algorithm>
#include <cmath>

namespace creact::text_edit {
    EditOutcome TextEditor::selectAll() {
        return select(0, value_.size());
    }

    EditOutcome TextEditor::select(size_t anchor, size_t focus, bool upstream) {
        state_.preferredX.reset();

        return selectKeepingColumn(anchor, focus, upstream);
    }

    EditOutcome TextEditor::selectKeepingColumn(size_t anchor, size_t focus, bool upstream) {
        state_.history.seal();
        if (anchor == state_.anchor && focus == state_.focus && upstream == state_.upstream) return handled();

        state_.anchor = anchor;
        state_.focus = focus;
        state_.upstream = upstream;
        ++state_.revision;
        node_.dirtyPaint = true;

        return {.handled = true, .selectionChanged = true};
    }

    EditOutcome TextEditor::move(size_t to, bool extend) {
        return select(extend ? state_.anchor : to, to);
    }

    size_t TextEditor::step(size_t from, Direction direction, Unit unit) const {
        const bool forward = direction == Direction::Forward;
        switch (unit) {
            case Unit::Word:
                if (isSecure(node_)) return forward ? value_.size() : 0;

                if (!forward) return prevWordStart(value_, from);

                return keymap_ == Keymap::Mac ? nextWordEnd(value_, from) : nextWordStart(value_, from);
            case Unit::Line: {
                const ByteRange line = caretLineRange();
                const size_t edge = forward ? line.end : line.begin;
                if (forward ? edge > from : edge < from) return edge;

                break;
            }
            case Unit::Char: break;
        }

        return forward ? nextBoundary(value_, from) : prevBoundary(value_, from);
    }

    EditOutcome TextEditor::moveHorizontally(Direction direction, bool extend, Unit unit) {
        if (!extend && state_.hasSelection() && unit == Unit::Char) {
            return move(direction == Direction::Forward ? state_.selectionEnd() : state_.selectionStart(), false);
        }

        return move(step(state_.focus, direction, unit), extend);
    }

    ByteRange TextEditor::caretLineRange() const {
        if (!isMultiline(node_)) return {0, value_.size()};

        const FieldLayout layout(node_, glyphs_);
        const size_t i = layout.caretLine(state_);

        return {layout.toValue(layout.line(i).begin), layout.toValue(layout.lineVisualEnd(i))};
    }

    EditOutcome TextEditor::moveToTextEdge(Direction direction, bool extend) {
        return move(direction == Direction::Forward ? value_.size() : 0, extend);
    }

    EditOutcome TextEditor::moveToLineEdge(Direction direction, bool extend) {
        if (!isMultiline(node_)) return moveToTextEdge(direction, extend);

        const FieldLayout layout(node_, glyphs_);
        const size_t i = layout.caretLine(state_);
        const ByteRange line = layout.line(i);
        const size_t end = layout.lineVisualEnd(i);
        const bool toEnd = direction == Direction::Forward;
        const size_t to = layout.toValue(toEnd ? end : line.begin);
        const bool upstream = toEnd && layout.softBreak(i) && end == line.end;

        return select(extend ? state_.anchor : to, to, upstream);
    }

    EditOutcome TextEditor::moveVertically(int lines, bool extend) {
        const FieldLayout layout(node_, glyphs_);
        const size_t line = layout.caretLine(state_);
        const float x = state_.preferredX
                            ? *state_.preferredX
                            : layout.alignOffset(line) + layout.penAt(line, layout.toDisplay(state_.focus));
        const long target = long(line) + lines;
        if (target < 0) return move(0, extend);

        if (target >= long(layout.lineCount())) return move(value_.size(), extend);

        const size_t targetLine = size_t(target);
        const CaretHit hit = layout.displayByteOnLine(targetLine, x - layout.alignOffset(targetLine));
        const size_t to = layout.toValue(hit.byte);
        EditOutcome out = selectKeepingColumn(extend ? state_.anchor : to, to, hit.upstream);
        state_.preferredX = x;

        return out;
    }

    int TextEditor::visibleRows() const {
        const FieldLayout layout(node_, glyphs_);
        if (layout.lineAdvance() <= 0.0f) return 1;

        return std::max(1, int(std::floor(layout.contentHeight() / layout.lineAdvance())));
    }

    ByteRange TextEditor::unitAt(size_t byte, TextEditState::DragUnit unit) const {
        switch (unit) {
            case TextEditState::DragUnit::Word:
                return isSecure(node_) ? ByteRange{0, value_.size()} : wordAt(value_, byte);
            case TextEditState::DragUnit::Line:
                return isMultiline(node_) ? ByteRange{lineStart(value_, byte), lineEnd(value_, byte)}
                                          : ByteRange{0, value_.size()};
            case TextEditState::DragUnit::Character:
            case TextEditState::DragUnit::None: break;
        }

        return {byte, byte};
    }

    EditOutcome TextEditor::pointerDown(float localX, float localY, bool extend, int clickCount) {
        const CaretHit hit = FieldLayout(node_, glyphs_).hitTest(localX, localY, state_);
        if (clickCount == 2 && !extend) return selectUnitAt(hit.byte, TextEditState::DragUnit::Word);
        if (clickCount > 2 && !extend) return selectUnitAt(hit.byte, TextEditState::DragUnit::Line);

        state_.drag = TextEditState::DragUnit::Character;
        const size_t anchor = extend ? state_.anchor : hit.byte;
        state_.dragBegin = state_.dragEnd = anchor;

        return select(anchor, hit.byte, hit.upstream);
    }

    EditOutcome TextEditor::selectUnitAt(size_t hit, TextEditState::DragUnit unit) {
        state_.drag = unit;
        const ByteRange r = unitAt(hit, unit);
        state_.dragBegin = r.begin;
        state_.dragEnd = r.end;

        return select(r.begin, r.end);
    }

    EditOutcome TextEditor::pointerDrag(float localX, float localY) {
        if (state_.drag == TextEditState::DragUnit::None) return {};

        const CaretHit hit = FieldLayout(node_, glyphs_).hitTest(localX, localY, state_);
        if (state_.drag == TextEditState::DragUnit::Character) return select(state_.dragBegin, hit.byte, hit.upstream);

        const ByteRange r = unitAt(hit.byte, state_.drag);
        if (r.begin < state_.dragBegin) return select(state_.dragEnd, r.begin);

        return select(state_.dragBegin, std::max(r.end, state_.dragEnd));
    }

    void TextEditor::pointerUp() {
        state_.drag = TextEditState::DragUnit::None;
    }

    EditOutcome TextEditor::focusGained(FocusCause cause) {
        const bool first = !state_.focusedBefore;
        state_.focusedBefore = true;
        if (cause == FocusCause::Traversal && !isMultiline(node_)) return selectAll();

        if (cause == FocusCause::Programmatic && first) return select(value_.size(), value_.size());

        return {};
    }
}
