#include "text_edit/field_layout.h"

#include <algorithm>
#include <cmath>

namespace creact::text_edit {
    namespace {
        float scrollToShow(float scroll, float start, float extent, float viewport, float content) {
            if (start + extent - scroll > viewport) scroll = start + extent - viewport;

            if (start < scroll) scroll = start;

            return std::clamp(scroll, 0.0f, std::max(0.0f, content - viewport));
        }
    }

    float FieldLayout::localX(size_t i, size_t displayByte, float scrollX) const {
        return contentLeft_ + alignOffset(i) + penAt(i, displayByte) - scrollX;
    }

    float FieldLayout::caretLocalX(const TextEditState &state) const {
        const float x = localX(caretLine(state), toDisplay(state.focus), state.scrollX);

        return wraps_ ? std::min(x, contentLeft_ + std::max(0.0f, contentWidth_ - kCaretRoom)) : x;
    }

    float FieldLayout::lineTop(size_t i, float scrollY) const {
        return blockTop_ + float(i) * lineAdvance_ - scrollY;
    }

    size_t FieldLayout::displayByteAt(size_t i, float x) const {
        const ByteRange &range = clampedLine(i);
        float pen = 0.0f;
        uint32_t prevCp = 0;
        for (size_t at = range.begin; at < range.end;) {
            const size_t next = std::min(nextBoundary(*display_, at), range.end);
            const float width = advanceOver(at, next, prevCp);
            if (x < pen + width * 0.5f) return at;

            pen += width;
            at = next;
        }

        return range.end;
    }

    CaretHit FieldLayout::displayByteOnLine(size_t i, float x) const {
        i = std::min(i, lines_.size() - 1);
        const size_t at = std::min(displayByteAt(i, x), lineVisualEnd(i));

        return {at, lines_[i].soft && at == lines_[i].range.end};
    }

    size_t FieldLayout::lineAtY(float y, float scrollY) const {
        if (!multiline_ || lineAdvance_ <= 0.0f) return 0;

        const float row = std::floor((y - blockTop_ + scrollY) / lineAdvance_);

        return row <= 0.0f ? 0 : std::min(size_t(row), lines_.size() - 1);
    }

    CaretHit FieldLayout::hitTest(float x, float y, const TextEditState &state) const {
        const size_t i = lineAtY(y, state.scrollY);
        const CaretHit onLine = displayByteOnLine(i, x - contentLeft_ + state.scrollX - alignOffset(i));

        return {toValue(onLine.byte), onLine.upstream};
    }

    void FieldLayout::scrollToCaret(TextEditState &state) const {
        const size_t i = caretLine(state);
        state.scrollX = wraps_ ? 0.0f
                               : scrollToShow(state.scrollX, alignOffset(i) + penAt(i, toDisplay(state.focus)),
                                              kCaretRoom, contentWidth_, maxLineWidth() + kCaretRoom);
        state.scrollY = multiline_ ? scrollToShow(state.scrollY, float(i) * lineAdvance_, lineAdvance_, contentHeight_,
                                                  textHeight())
                                   : 0.0f;
    }
}
