#include "render/style/gradient/gradient_direction.h"

#include "render/style/css_parts.h"

#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        struct Sides {
            bool top = false, right = false, bottom = false, left = false;

            bool opposed() const { return (top && bottom) || (left && right); }
        };

        bool *sideNamed(std::string_view word, Sides &sides) {
            if (cssIs(word, "top")) return &sides.top;

            if (cssIs(word, "right")) return &sides.right;

            if (cssIs(word, "bottom")) return &sides.bottom;

            if (cssIs(word, "left")) return &sides.left;

            return nullptr;
        }

        std::optional<LinearDirection> sideDirection(const Sides &s) {
            if (s.top && s.right) return LinearDirection{45.0f, 1, -1};

            if (s.right && s.bottom) return LinearDirection{135.0f, 1, 1};

            if (s.bottom && s.left) return LinearDirection{225.0f, -1, 1};

            if (s.left && s.top) return LinearDirection{315.0f, -1, -1};

            if (s.top) return LinearDirection{0.0f};

            if (s.right) return LinearDirection{90.0f};

            if (s.bottom) return LinearDirection{180.0f};

            if (s.left) return LinearDirection{270.0f};

            return std::nullopt;
        }

        std::optional<LinearDirection> parseToDirection(std::span<const std::string_view> words) {
            if (words.empty() || words.size() > 2) return std::nullopt;

            Sides sides;
            for (std::string_view word: words) {
                bool *side = sideNamed(word, sides);
                if (!side || *side) return std::nullopt;

                *side = true;
            }

            return sides.opposed() ? std::nullopt : sideDirection(sides);
        }
    }

    std::optional<LinearDirection> parseLinearDirection(std::string_view spec) {
        const std::vector<std::string_view> words = cssSplitTop(spec);
        if (!words.empty() && cssIs(words[0], "to")) return parseToDirection(std::span(words).subspan(1));

        const std::optional<float> deg = cssAngle(spec);
        if (!deg) return std::nullopt;

        return LinearDirection{*deg};
    }
}
