#include "layout/text_line_boxes.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace creact {
    namespace {
        struct LineExtent {
            float above = 0.0f;
            float below = 0.0f;
        };

        void markRunsOnLine(std::vector<uint8_t> &present, const TextLayoutResult &r, const TextLine &line) {
            std::fill(present.begin(), present.end(), uint8_t(0));
            present[0] = 1;
            for (uint32_t k = line.first; k < line.last && k < r.chars.size(); ++k) {
                if (r.chars[k].run < present.size()) present[r.chars[k].run] = 1;
            }
        }

        LineExtent lineExtentOf(const std::vector<uint8_t> &present, const std::vector<TextRunMetrics> &metrics) {
            LineExtent e;
            float topAligned = 0.0f;
            float bottomAligned = 0.0f;
            for (size_t i = 0; i < metrics.size(); ++i) {
                if (!present[i]) continue;

                const TextRunMetrics &m = metrics[i];
                if (m.lineTop) {
                    topAligned = std::max(topAligned, m.above + m.below);
                } else if (m.lineBottom) {
                    bottomAligned = std::max(bottomAligned, m.above + m.below);
                } else {
                    e.above = std::max(e.above, m.above + m.raise);
                    e.below = std::max(e.below, m.below - m.raise);
                }
            }

            if (topAligned > e.above + e.below) e.below = topAligned - e.above;

            if (bottomAligned > e.above + e.below) e.above = bottomAligned - e.below;

            return e;
        }
    }

    void stackTextLineBoxes(TextLayoutResult &r) {
        r.height = 0.0f;
        if (r.runMetrics.empty()) return;

        std::vector<uint8_t> present(r.runMetrics.size(), 0);
        float y = 0.0f;
        for (TextLine &line: r.lines) {
            markRunsOnLine(present, r, line);
            const LineExtent e = lineExtentOf(present, r.runMetrics);
            line.top = y;
            line.height = e.above + e.below;
            line.baseline = y + e.above;
            y += line.height;
        }

        r.height = y;
    }
}
