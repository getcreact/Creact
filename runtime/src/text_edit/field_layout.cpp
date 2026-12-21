#include "text_edit/field_layout.h"

#include "core/ascii.h"
#include "core/utf8.h"
#include "render/font_weight.h"
#include "render/text_style.h"
#include "text_edit/field_props.h"

#include <algorithm>
#include <string_view>

namespace creact::text_edit {
    namespace {
        constexpr float kFallbackAscent = 0.8f;
        constexpr float kFallbackDescent = 0.2f;
        constexpr std::string_view kMaskBullet = "\xE2\x80\xA2";
    }

    bool isMultiline(const PrimitiveNode &node) {
        return node.input().multiline && !isSecure(node);
    }

    bool isSecure(const PrimitiveNode &node) {
        return node.input().secure || propIs(node, "type", "password");
    }

    bool softWraps(const PrimitiveNode &node) {
        return isMultiline(node) && !propIs(node, "wrap", "off");
    }

    bool showsFocus(const PrimitiveNode &node) {
        return node.input().focused || node.input().edit.focused;
    }

    void syncEditState(PrimitiveNode &node) {
        TextInputState &input = node.editInput();
        TextEditState &edit = input.edit;
        const std::string &value = node.paint.textValue;
        size_t anchor = edit.anchor;
        size_t focus = edit.focus;
        if (input.caretPos != edit.appliedCaretPos) {
            edit.appliedCaretPos = input.caretPos;
            anchor = focus = byteForUtf16(value, std::max(edit.appliedCaretPos, 0));
        }

        anchor = snapToBoundary(value, anchor);
        focus = snapToBoundary(value, focus);
        if (anchor != edit.anchor || focus != edit.focus) edit.resetSelection(anchor, focus);
    }

    void setValueFromApp(PrimitiveNode &node, std::string_view value) {
        if (node.paint.textValue != value) {
            TextEditState &edit = node.editInput().edit;
            edit.history.clear();
            ++edit.revision;
            node.paint.textValue.assign(value);
        }

        syncEditState(node);
    }

    FieldLayout::FieldLayout(const PrimitiveNode &node, MeasureGlyphSource *glyphs, std::optional<float> contentWidth)
        : paint_(node.paint), multiline_(isMultiline(node)), secure_(isSecure(node)), display_(&paint_.textValue) {
        if (secure_) {
            const size_t n = clusterCount(paint_.textValue, paint_.textValue.size());
            masked_.reserve(n * kMaskBullet.size());
            for (size_t i = 0; i < n; ++i) masked_ += kMaskBullet;
            display_ = &masked_;
        }

        const int weight = resolvedFontWeight(paint_);
        void *handle = glyphs ? glyphs->findFontStyled(paint_.fontFamily, weight, paint_.text.fontStyle) : nullptr;
        font_ = Font{glyphs, handle, resolvedFontSize(paint_), weight};

        applyLineMetrics(fontLineMetrics());
        placeInBox(node.layout, contentWidth);
        wraps_ = softWraps(node) && contentWidth_ > 0.0f;
        splitLines();
        measureLineWidths();
    }

    LineMetrics FieldLayout::fontLineMetrics() const {
        LineMetrics m;
        if (font_.glyphs) m = font_.glyphs->lineMetrics(font_.handle, font_.size);

        if (m.ascent + m.descent <= 0.0f) {
            m.ascent = font_.size * kFallbackAscent;
            m.descent = font_.size * kFallbackDescent;
            m.lineGap = 0.0f;
        }

        return m;
    }

    void FieldLayout::applyLineMetrics(const LineMetrics &m) {
        const bool normal = paint_.lineHeightUnit == LineHeightUnit::Normal;
        glyphHeight_ = m.ascent + m.descent;
        lineAdvance_ = resolveLineAdvance(paint_.lineHeightUnit, paint_.lineHeightValue, font_.size,
                                          glyphHeight_ + m.lineGap);
        glyphOffset_ = normal ? 0.0f : (lineAdvance_ - glyphHeight_) * 0.5f;
    }

    void FieldLayout::placeInBox(const PrimitiveNode::Layout &box, std::optional<float> contentWidth) {
        const bool normal = paint_.lineHeightUnit == LineHeightUnit::Normal;
        const float innerH = box.h - box.padT - box.padB;
        const float lineBox = normal ? glyphHeight_ : lineAdvance_;
        contentLeft_ = box.padL;
        contentWidth_ = std::max(0.0f, contentWidth.value_or(box.w - box.padL - box.padR));
        contentHeight_ = std::max(0.0f, innerH);
        blockTop_ = multiline_ ? box.padT : box.padT + std::max(0.0f, (innerH - lineBox) * 0.5f);
    }

    size_t FieldLayout::toDisplay(size_t valueByte) const {
        const std::string &value = paint_.textValue;

        return secure_ ? clusterCount(value, valueByte) * kMaskBullet.size() : std::min(valueByte, value.size());
    }

    size_t FieldLayout::toValue(size_t displayByte) const {
        const std::string &value = paint_.textValue;

        return secure_ ? byteForCluster(value, displayByte / kMaskBullet.size()) : std::min(displayByte, value.size());
    }

    size_t FieldLayout::lineOf(size_t displayByte, bool upstream) const {
        for (size_t i = 0; i + 1 < lines_.size(); ++i) {
            const Line &wrapped = lines_[i];
            if (displayByte < wrapped.range.end || (displayByte == wrapped.range.end && (!wrapped.soft || upstream)))
                return i;
        }

        return lines_.size() - 1;
    }

    size_t FieldLayout::caretLine(const TextEditState &state) const {
        return lineOf(toDisplay(state.focus), state.upstream);
    }

    size_t FieldLayout::lineVisualEnd(size_t i) const {
        const Line &wrapped = lines_[i];
        size_t end = wrapped.range.end;
        if (wrapped.soft) {
            while (end > wrapped.range.begin && isBlank((*display_)[end - 1])) --end;
        }

        return end;
    }

    float FieldLayout::fallbackAdvance() const {
        return font_.size * (font_.weight >= kFontWeightSemiBold ? 0.72f : 0.62f) + 1.0f + paint_.letterSpacing;
    }

    std::optional<float> FieldLayout::advance(uint32_t prevCp, uint32_t cp) const {
        if (!font_.glyphs) return fallbackAdvance();

        MeasureGlyphSource &g = *font_.glyphs;
        const GlyphMetrics glyph = g.glyphMetrics(font_.handle, font_.size, font_.weight, cp);
        if (!glyph.valid) return std::nullopt;

        float kern = 0.0f;
        if (prevCp != 0) kern = g.kerning(font_.handle, font_.size, prevCp, cp);

        return kern + glyph.advance + paint_.letterSpacing;
    }

    float FieldLayout::advanceOver(size_t begin, size_t end, uint32_t &prevCp) const {
        const char *cursor = display_->data() + begin;
        const char *stop = display_->data() + end;
        float width = 0.0f;
        while (cursor < stop) {
            const uint32_t cp = transformedCodepoint(decodeUtf8(cursor, stop), paint_.text.isUppercase());
            if (isLineBreak(cp)) continue;

            if (const std::optional<float> a = advance(prevCp, cp)) {
                width += *a;
                prevCp = cp;
            }
        }

        return width;
    }

    const ByteRange &FieldLayout::clampedLine(size_t i) const {
        return lines_[std::min(i, lines_.size() - 1)].range;
    }

    float FieldLayout::penAt(size_t i, size_t displayByte) const {
        const ByteRange &range = clampedLine(i);
        uint32_t prevCp = 0;

        return advanceOver(range.begin, std::clamp(displayByte, range.begin, range.end), prevCp);
    }

    float FieldLayout::digitWidth() const {
        return advance(0, '0').value_or(fallbackAdvance());
    }

    float FieldLayout::alignOffset(size_t i) const {
        const float spare = std::max(0.0f, contentWidth_ - lineWidth(i));
        switch (paint_.textAlign) {
            case TextAlign::Center: return spare * 0.5f;
            case TextAlign::End: return spare;
            default: return 0.0f;
        }
    }
}
