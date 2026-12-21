#include "render/backend/draw/text_lines.h"

#include <algorithm>

namespace creact {
    namespace {
        TextAlign alignFor(const TextLine &line, TextAlign textAlign, TextAlignLastMode alignLast) {
            const bool last = line.forced || line.ellipsis;
            if (!last) return textAlign;

            switch (alignLast) {
                case TextAlignLastMode::Start: return TextAlign::Start;
                case TextAlignLastMode::Center: return TextAlign::Center;
                case TextAlignLastMode::End: return TextAlign::End;
                case TextAlignLastMode::Justify: return line.ellipsis ? TextAlign::Start : TextAlign::Justify;
                case TextAlignLastMode::Auto: break;
            }

            return textAlign == TextAlign::Justify ? TextAlign::Start : textAlign;
        }
    }

    LinePlacement placeLine(const TextLine &line, TextAlign textAlign, TextAlignLastMode alignLast, float avail) {
        LinePlacement out;
        out.x = line.indent;
        if (avail < 0.0f) return out;

        const float free = std::max(0.0f, avail - line.indent - line.width);
        switch (alignFor(line, textAlign, alignLast)) {
            case TextAlign::Center: out.x += free * 0.5f; break;
            case TextAlign::End: out.x += free; break;
            case TextAlign::Justify:
                if (line.separators > 0) out.separatorExtra = free / float(line.separators);
                else if (line.cjkGaps > 0) out.charExtra = free / float(line.cjkGaps);
                break;
            default: break;
        }

        return out;
    }
}
