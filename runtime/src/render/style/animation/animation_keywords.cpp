#include "render/style/animation/animation_keywords.h"

#include "core/ascii.h"
#include "render/style/css_parts.h"
#include "render/style/css_scan.h"

#include <optional>
#include <string_view>

namespace creact {
    namespace {
        constexpr CssKeyword<FillMode> kFillKeywords[] = {
            {"none", FillMode::None},
            {"forwards", FillMode::Forwards},
            {"backwards", FillMode::Backwards},
            {"both", FillMode::Both},
        };

        constexpr CssKeyword<PlaybackDirection> kDirectionKeywords[] = {
            {"normal", PlaybackDirection::Normal},
            {"reverse", PlaybackDirection::Reverse},
            {"alternate", PlaybackDirection::Alternate},
            {"alternate-reverse", PlaybackDirection::AlternateReverse},
        };

        constexpr CssKeyword<bool> kPausedKeywords[] = {
            {"running", false},
            {"paused", true},
        };

        bool startsLikeNumber(std::string_view s) {
            return !s.empty() && (s[0] == '.' || isAsciiDigit(s[0]));
        }
    }

    std::optional<FillMode> parseFillMode(std::string_view s) {
        return cssKeyword<FillMode>(s, kFillKeywords);
    }

    std::optional<PlaybackDirection> parsePlaybackDirection(std::string_view s) {
        return cssKeyword<PlaybackDirection>(s, kDirectionKeywords);
    }

    std::optional<bool> parsePaused(std::string_view s) {
        return cssKeyword<bool>(s, kPausedKeywords);
    }

    std::optional<IterationCount> parseIterationCount(std::string_view s) {
        if (cssIEquals(s, "infinite")) return IterationCount{.infinite = true};

        if (!startsLikeNumber(s)) return std::nullopt;

        CssScanner c(s);
        double n = 0;
        if (!c.parseNumber(&n) || !c.eof() || n < 0) return std::nullopt;

        return IterationCount{.count = n};
    }

    void applyIterationCount(AnimationSpec &spec, const IterationCount &count) {
        spec.infinite = count.infinite;
        if (!count.infinite) spec.iterations = count.count;
    }
}
