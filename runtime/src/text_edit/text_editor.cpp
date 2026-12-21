#include "text_edit/text_editor.h"

#include "core/steady_clock.h"
#include "core/utf8.h"
#include "text_edit/field_layout.h"
#include "text_edit/field_props.h"

#include <algorithm>
#include <climits>

namespace creact::text_edit {
    namespace {
        bool singleCodepoint(std::string_view text) {
            const char *cursor = text.data();
            const char *end = cursor + text.size();
            decodeUtf8(cursor, end);

            return cursor == end;
        }
    }

    Keymap hostKeymap() {
#if defined(__APPLE__)
        return Keymap::Mac;
#else
        return Keymap::Standard;
#endif
    }

    TextEditor::TextEditor(PrimitiveNode &node, MeasureGlyphSource *glyphs, Keymap keymap)
        : node_(node), value_(node.paint.textValue), state_(node.editInput().edit), glyphs_(glyphs), keymap_(keymap) {
        syncEditState(node);
    }

    bool TextEditor::editable() const {
        return !boolProp(node_, "disabled") && !boolProp(node_, "readOnly");
    }

    EditOutcome TextEditor::handled() {
        return {.handled = true};
    }

    EditOutcome TextEditor::type(std::string_view text, bool imeCommit) {
        const std::string clean = stripControls(text, false, false);
        if (clean.empty()) return {};

        return insert(clean, imeCommit || !singleCodepoint(clean) ? EditKind::Discrete : EditKind::Typing);
    }

    EditOutcome TextEditor::requestPaste() const {
        EditOutcome out = handled();
        out.paste = editable();

        return out;
    }

    EditOutcome TextEditor::paste(std::string_view text) {
        const std::string clean = stripControls(normalizeNewlines(text), isMultiline(node_), true);

        return clean.empty() ? replaceSelection(clean, EditKind::Discrete) : insert(clean, EditKind::Discrete);
    }

    EditOutcome TextEditor::copySelection() {
        if (!state_.hasSelection() || isSecure(node_)) return handled();

        EditOutcome out = handled();
        out.copy = true;
        out.copyText = value_.substr(state_.selectionStart(), state_.selectionEnd() - state_.selectionStart());

        return out;
    }

    EditOutcome TextEditor::requestCut() {
        EditOutcome out = copySelection();
        out.cut = out.copy && editable();

        return out;
    }

    EditOutcome TextEditor::cut() {
        EditOutcome copied = copySelection();
        if (!copied.copy || !editable()) return copied;

        EditOutcome out = replaceSelection({}, EditKind::Discrete);
        out.copy = true;
        out.copyText = std::move(copied.copyText);

        return out;
    }

    double TextEditor::now() const {
        return nowMs_ ? *nowMs_ : steadyClockMs();
    }

    std::string TextEditor::fitMaxLength(const std::string &text) const {
        const std::optional<double> maxLength = numberProp(node_, "maxLength");
        if (!maxLength || *maxLength < 0.0) return text;

        const int limit = int(std::min(*maxLength, double(INT_MAX)));
        const int selected = utf16Units(value_, state_.selectionEnd()) - utf16Units(value_, state_.selectionStart());
        const int kept = utf16Units(value_, value_.size()) - selected;
        const int room = std::max(limit - kept, selected);
        if (room <= 0) return {};

        return text.substr(0, utf16PrefixBytes(text, room));
    }

    EditOutcome TextEditor::insert(const std::string &text, EditKind kind) {
        if (!editable()) return handled();

        const std::string fitted = fitMaxLength(text);

        return fitted.empty() ? handled() : replaceSelection(fitted, kind);
    }

    EditOutcome TextEditor::undo() {
        if (!editable()) return handled();

        const EditStep *s = state_.history.undo();

        return s ? applyStep(s->at, s->inserted.size(), s->removed, s->anchorBefore, s->focusBefore) : handled();
    }

    EditOutcome TextEditor::redo() {
        if (!editable()) return handled();

        const EditStep *s = state_.history.redo();

        return s ? applyStep(s->at, s->removed.size(), s->inserted, s->anchorAfter, s->focusAfter) : handled();
    }

    EditOutcome TextEditor::applyStep(size_t at, size_t removedBytes, const std::string &text, size_t anchor,
                                      size_t focus) {
        if (at > value_.size()) return handled();

        value_.replace(at, std::min(removedBytes, value_.size() - at), text);

        return valueChanged(snapToBoundary(value_, anchor), snapToBoundary(value_, focus));
    }

    EditOutcome TextEditor::replaceSelection(const std::string &text, EditKind kind) {
        return replaceRange(state_.selectionStart(), state_.selectionEnd(), text, kind);
    }

    EditOutcome TextEditor::replaceRange(size_t begin, size_t end, const std::string &text, EditKind kind) {
        if (!editable() || (text.empty() && begin == end)) return handled();

        const size_t caret = begin + text.size();
        EditStep step{begin, value_.substr(begin, end - begin), text, state_.anchor, state_.focus, caret, caret};
        value_.replace(begin, end - begin, text);
        state_.history.record(kind, std::move(step), now());

        return valueChanged(caret, caret);
    }

    EditOutcome TextEditor::valueChanged(size_t anchor, size_t focus) {
        state_.resetSelection(anchor, focus);
        node_.dirtyPaint = true;

        return {.handled = true, .valueChanged = true, .selectionChanged = true};
    }

    EditOutcome TextEditor::erase(Direction direction, Unit unit) {
        if (state_.hasSelection()) return replaceSelection({}, EditKind::Discrete);

        const size_t at = state_.focus;
        const size_t to = step(at, direction, unit);
        const EditKind kind = direction == Direction::Forward ? EditKind::DeleteForward : EditKind::DeleteBackward;

        return replaceRange(std::min(at, to), std::max(at, to), {}, kind);
    }
}
