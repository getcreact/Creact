#ifndef CREACT_RENDER_BACKEND_DRAW_TEXT_LINES_H
#define CREACT_RENDER_BACKEND_DRAW_TEXT_LINES_H

#include "render/text_layout_cache.h"

#include <cstdint>
#include <optional>

namespace creact {
    struct LinePlacement {
        float x = 0.0f;
        float separatorExtra = 0.0f;
        float charExtra = 0.0f;
    };

    struct RunSpan {
        uint16_t run = 0;
        float x0 = 0.0f;
        float x1 = 0.0f;
    };

    LinePlacement placeLine(const TextLine &line, TextAlign textAlign, TextAlignLastMode alignLast, float avail);

    template<class OnChar>
    void forEachPen(const TextLayoutResult &r, const TextLine &line, const LinePlacement &place, float left,
                    OnChar &&onChar) {
        const float x = left + place.x;
        float extra = 0.0f;
        for (uint32_t k = line.first; k < line.contentEnd; ++k) {
            const TextChar &c = r.chars[k];
            onChar(c, x + c.x + extra);
            if (has(c.flags, CharFlags::WordSeparator)) extra += place.separatorExtra;

            if (!has(c.flags, CharFlags::Hidden)) extra += place.charExtra;
        }
    }

    template<class OnMark>
    float appendLineMarks(const TextLayoutResult &r, const TextLine &line, float end, OnMark &&onMark) {
        if (line.hyphen) {
            onMark(kHyphenCp, end);
            end += r.hyphenAdvance;
        }

        if (line.ellipsis) {
            onMark(kEllipsisCp, end);
            end += r.ellipsisAdvance;
        }

        return end;
    }

    template<class OnGlyph, class OnSpan>
    void forEachRunSpan(const TextLayoutResult &r, const TextLine &line, const LinePlacement &place, float left,
                        OnGlyph &&onGlyph, OnSpan &&onSpan) {
        std::optional<RunSpan> span;
        forEachPen(r, line, place, left, [&](const TextChar &c, float pen) {
            if (!span || span->run != c.run) {
                if (span) {
                    span->x1 = pen;
                    onSpan(*span);
                }

                span = RunSpan{c.run, pen, pen};
            }

            span->x1 = pen + c.advance;
            onGlyph(c.cp, c.flags, c.run, pen);
        });
        if (!span) return;

        span->x1 = appendLineMarks(r, line, span->x1,
                                   [&](uint32_t cp, float pen) { onGlyph(cp, CharFlags::None, span->run, pen); });
        onSpan(*span);
    }
}

#endif
