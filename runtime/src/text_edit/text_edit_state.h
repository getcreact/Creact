#ifndef CREACT_TEXT_EDIT_TEXT_EDIT_STATE_H
#define CREACT_TEXT_EDIT_TEXT_EDIT_STATE_H

#include "text_edit/edit_history.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace creact {
    struct TextEditState {
        enum class DragUnit : uint8_t { None, Character, Word, Line };

        size_t anchor = 0;
        size_t focus = 0;
        int appliedCaretPos = 0;
        float scrollX = 0.0f;
        float scrollY = 0.0f;
        std::optional<float> preferredX;
        uint32_t revision = 0;
        bool upstream = false;
        bool focused = false;
        bool focusedBefore = false;

        DragUnit drag = DragUnit::None;
        size_t dragBegin = 0;
        size_t dragEnd = 0;

        std::optional<double> lastClickMs;
        float lastClickX = 0.0f;
        float lastClickY = 0.0f;
        int clickCount = 0;

        text_edit::EditHistory history;

        size_t selectionStart() const { return std::min(anchor, focus); }

        size_t selectionEnd() const { return std::max(anchor, focus); }

        bool hasSelection() const { return anchor != focus; }

        void resetSelection(size_t newAnchor, size_t newFocus) {
            anchor = newAnchor;
            focus = newFocus;
            preferredX.reset();
            upstream = false;
            ++revision;
        }
    };
}

#endif
