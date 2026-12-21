#include "text_edit/field_layout.h"

#include "core/ascii.h"
#include "render/text_style.h"

#include <algorithm>

namespace creact::text_edit {
    void FieldLayout::splitLines() {
        const std::string &d = *display_;
        if (!multiline_) {
            lines_.push_back({{0, d.size()}});

            return;
        }

        size_t begin = 0;
        for (size_t nl = d.find('\n'); nl != std::string::npos; nl = d.find('\n', begin)) {
            wrapParagraph(begin, nl);
            begin = nl + 1;
        }

        wrapParagraph(begin, d.size());
    }

    struct FieldLayout::WrapRun {
        size_t lineBegin = 0;
        size_t wordBegin = 0;
        float width = 0.0f;
        float widthBeforeWord = 0.0f;
        bool afterBlank = false;

        explicit WrapRun(size_t begin) : lineBegin(begin), wordBegin(begin) {}

        void startWordIfAfterBlank(size_t at) {
            if (!afterBlank) return;

            wordBegin = at;
            widthBeforeWord = width;
            afterBlank = false;
        }

        bool overflows(size_t at, float clusterWidth, float limit) const {
            return at > lineBegin && width + clusterWidth > limit + kTextFitTolerance;
        }

        bool hasWordToMove() const { return wordBegin > lineBegin; }

        ByteRange breakBeforeWord() {
            const ByteRange soft{lineBegin, wordBegin};
            width -= widthBeforeWord;
            widthBeforeWord = 0.0f;
            lineBegin = wordBegin;

            return soft;
        }

        ByteRange breakAt(size_t at) {
            const ByteRange soft{lineBegin, at};
            width = 0.0f;
            widthBeforeWord = 0.0f;
            lineBegin = wordBegin = at;

            return soft;
        }
    };

    void FieldLayout::wrapParagraph(size_t begin, size_t end) {
        if (!wraps_ || end - begin < 2) {
            lines_.push_back({{begin, end}});

            return;
        }

        const std::string &d = *display_;
        WrapRun run(begin);
        uint32_t prevCp = 0;
        for (size_t at = begin; at < end;) {
            const size_t next = std::min(nextBoundary(d, at), end);
            const float width = advanceOver(at, next, prevCp);
            if (isBlank(d[at])) run.afterBlank = true;
            else wrapBeforeCluster(run, at, width);

            run.width += width;
            at = next;
        }

        lines_.push_back({{run.lineBegin, end}});
    }

    void FieldLayout::wrapBeforeCluster(WrapRun &run, size_t at, float width) {
        run.startWordIfAfterBlank(at);
        if (!run.overflows(at, width, contentWidth_)) return;

        if (run.hasWordToMove()) {
            lines_.push_back({run.breakBeforeWord(), true});
            if (!run.overflows(at, width, contentWidth_)) return;
        }

        lines_.push_back({run.breakAt(at), true});
    }

    void FieldLayout::measureLineWidths() {
        for (size_t i = 0; i < lines_.size(); ++i) {
            lines_[i].width = penAt(i, lineVisualEnd(i));
            maxLineWidth_ = std::max(maxLineWidth_, lines_[i].width);
        }
    }
}
