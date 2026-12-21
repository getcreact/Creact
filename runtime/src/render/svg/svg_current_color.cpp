#include "render/svg/svg_current_color.h"

#include "core/ascii.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace creact {
    namespace {
        constexpr std::string_view kCurrentColor = "currentcolor";

        size_t findCurrentColor(std::string_view markup, size_t from) {
            while (from + kCurrentColor.size() <= markup.size()) {
                if (asciiIEquals(markup.substr(from, kCurrentColor.size()), kCurrentColor)) return from;

                ++from;
            }

            return std::string_view::npos;
        }

        uint8_t channel(float v) {
            return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
        }

        std::string cssColor(const Color &c) {
            char buf[48];
            const int alpha = static_cast<int>(std::lround(std::clamp(c.a, 0.0f, 1.0f) * 1000.0f));
            if (alpha >= 1000) {
                std::snprintf(buf, sizeof buf, "#%02x%02x%02x", channel(c.r), channel(c.g), channel(c.b));
            } else {
                std::snprintf(buf, sizeof buf, "rgba(%d,%d,%d,0.%03d)", channel(c.r), channel(c.g), channel(c.b),
                              alpha);
            }

            return buf;
        }
    }

    bool usesCurrentColor(std::string_view markup) {
        return findCurrentColor(markup, 0) != std::string_view::npos;
    }

    std::string withCurrentColor(std::string_view markup, const Color &color) {
        const std::string replacement = cssColor(color);
        std::string out;
        out.reserve(markup.size() + 64);
        size_t from = 0;
        size_t at = findCurrentColor(markup, from);
        while (at != std::string_view::npos) {
            out.append(markup.substr(from, at - from));
            out += replacement;
            from = at + kCurrentColor.size();
            at = findCurrentColor(markup, from);
        }
        out.append(markup.substr(from));

        return out;
    }
}
