#ifndef CREACT_TEXT_EDIT_FIELD_LAYOUT_H
#define CREACT_TEXT_EDIT_FIELD_LAYOUT_H

#include "layout/text_metrics.h"
#include "render/primitive_node.h"
#include "text_edit/text_boundaries.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact::text_edit {
    constexpr float kCaretWidth = 1.0f;
    constexpr float kCaretGap = 1.0f;
    constexpr float kCaretRoom = kCaretGap + kCaretWidth;

    bool isMultiline(const PrimitiveNode &node);

    bool isSecure(const PrimitiveNode &node);

    bool softWraps(const PrimitiveNode &node);

    bool showsFocus(const PrimitiveNode &node);

    void syncEditState(PrimitiveNode &node);

    void setValueFromApp(PrimitiveNode &node, std::string_view value);

    struct CaretHit {
        size_t byte = 0;
        bool upstream = false;
    };

    class FieldLayout {
    public:
        FieldLayout(const PrimitiveNode &node, MeasureGlyphSource *glyphs,
                    std::optional<float> contentWidth = std::nullopt);

        FieldLayout(const FieldLayout &) = delete;

        FieldLayout &operator=(const FieldLayout &) = delete;

        bool multiline() const { return multiline_; }

        bool wraps() const { return wraps_; }

        const std::string &display() const { return *display_; }

        size_t toDisplay(size_t valueByte) const;

        size_t toValue(size_t displayByte) const;

        size_t lineCount() const { return lines_.size(); }

        ByteRange line(size_t i) const { return lines_[i].range; }

        bool softBreak(size_t i) const { return lines_[i].soft; }

        size_t lineOf(size_t displayByte, bool upstream = false) const;

        size_t caretLine(const TextEditState &state) const;

        size_t lineVisualEnd(size_t i) const;

        float contentLeft() const { return contentLeft_; }

        float contentWidth() const { return contentWidth_; }

        float contentHeight() const { return contentHeight_; }

        float blockTop() const { return blockTop_; }

        float lineAdvance() const { return lineAdvance_; }

        float glyphHeight() const { return glyphHeight_; }

        float glyphOffset() const { return glyphOffset_; }

        float textHeight() const { return float(lines_.size()) * lineAdvance_; }

        float lineWidth(size_t i) const { return lines_[i].width; }

        float maxLineWidth() const { return maxLineWidth_; }

        float digitWidth() const;

        float alignOffset(size_t i) const;

        float penAt(size_t i, size_t displayByte) const;

        float localX(size_t i, size_t displayByte, float scrollX) const;

        float caretLocalX(const TextEditState &state) const;

        float lineTop(size_t i, float scrollY) const;

        CaretHit displayByteOnLine(size_t i, float x) const;

        CaretHit hitTest(float x, float y, const TextEditState &state) const;

        void scrollToCaret(TextEditState &state) const;

    private:
        struct Font {
            MeasureGlyphSource *glyphs = nullptr;
            void *handle = nullptr;
            float size = 0.0f;
            int weight = 0;
        };

        struct Line {
            ByteRange range;
            bool soft = false;
            float width = 0.0f;
        };

        struct WrapRun;

        LineMetrics fontLineMetrics() const;

        void applyLineMetrics(const LineMetrics &m);

        void placeInBox(const PrimitiveNode::Layout &box, std::optional<float> contentWidth);

        void splitLines();

        void wrapParagraph(size_t begin, size_t end);

        void wrapBeforeCluster(WrapRun &run, size_t at, float width);

        void measureLineWidths();

        float fallbackAdvance() const;

        std::optional<float> advance(uint32_t prevCp, uint32_t cp) const;

        float advanceOver(size_t begin, size_t end, uint32_t &prevCp) const;

        const ByteRange &clampedLine(size_t i) const;

        size_t displayByteAt(size_t i, float x) const;

        size_t lineAtY(float y, float scrollY) const;

        const PrimitiveNode::Paint &paint_;
        Font font_;
        bool multiline_ = false;
        bool secure_ = false;
        bool wraps_ = false;
        const std::string *display_ = nullptr;
        std::string masked_;
        std::vector<Line> lines_;
        float contentLeft_ = 0.0f;
        float contentWidth_ = 0.0f;
        float contentHeight_ = 0.0f;
        float blockTop_ = 0.0f;
        float lineAdvance_ = 0.0f;
        float glyphHeight_ = 0.0f;
        float glyphOffset_ = 0.0f;
        float maxLineWidth_ = 0.0f;
    };
}

#endif
