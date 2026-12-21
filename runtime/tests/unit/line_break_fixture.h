#ifndef CREACT_TESTS_UNIT_LINE_BREAK_FIXTURE_H
#define CREACT_TESTS_UNIT_LINE_BREAK_FIXTURE_H

#include "layout/text_line_breaking.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    inline constexpr float kCharWidth = 10.0f;

    inline creact::TextChar charOf(char spec) {
        creact::TextChar c;
        c.cp = uint32_t(spec);
        c.advance = kCharWidth;
        switch (spec) {
            case ' ':
                c.flags = creact::CharFlags::Space | creact::CharFlags::WordSeparator | creact::CharFlags::BreakAfter;
                break;
            case '\n':
                c.flags = creact::CharFlags::Newline;
                c.advance = 0.0f;
                break;
            case '\t':
                c.flags = creact::CharFlags::Space | creact::CharFlags::Tab | creact::CharFlags::BreakAfter;
                c.advance = 0.0f;
                break;
            case '^':
                c.flags = creact::CharFlags::SoftHyphen | creact::CharFlags::Hidden | creact::CharFlags::BreakAfter;
                c.advance = 0.0f;
                break;
            case '+': c.flags = creact::CharFlags::Cluster; break;
            case '#': c.flags = creact::CharFlags::Cjk | creact::CharFlags::BreakAfter; break;
            default: break;
        }

        return c;
    }

    struct LineBreaker {
        std::string spec;
        creact::TextStyle style;
        creact::TextLayoutResult result;

        explicit LineBreaker(std::string text) : spec(std::move(text)) {
            result.hyphenAdvance = 4.0f;
            result.ellipsisAdvance = 6.0f;
        }

        const creact::TextLayoutResult &breakAt(float maxWidth, float tabWidth = 40.0f) {
            result.chars.clear();
            for (char c: spec) result.chars.push_back(charOf(c));

            result.tabWidth = tabWidth;
            creact::breakTextLines(result, style, maxWidth);

            return result;
        }

        std::vector<std::string> texts(float maxWidth) {
            breakAt(maxWidth);
            std::vector<std::string> out;
            for (const creact::TextLine &l: result.lines) out.push_back(spec.substr(l.first, l.contentEnd - l.first));

            return out;
        }
    };

    using Texts = std::vector<std::string>;
}

#endif
