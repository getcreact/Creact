#include "render/style/gradient/gradient_stops.h"

#include "core/math.h"
#include "render/style/css_parts.h"
#include "render/style/length_percentage.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        bool parseAngularPosition(std::string_view text, GradientStop &stop) {
            const std::optional<float> deg = cssAngle(text);
            if (!deg) return false;

            stop.offset = *deg / 360.0f;

            return true;
        }

        bool parseLengthPosition(std::string_view text, GradientStop &stop) {
            const std::optional<LengthPercentage> length = parseLengthPercentage(text);
            if (!length) return false;

            stop.offset = length->percent / 100.0f;
            stop.offsetPx = length->px;

            return true;
        }

        bool parsePosition(std::string_view text, bool angular, GradientStop &stop) {
            if (angular && !text.ends_with('%')) return parseAngularPosition(text, stop);

            return parseLengthPosition(text, stop);
        }

        void clampOffsetsMonotonic(std::span<GradientStop> stops) {
            float highest = stops.front().offset;
            for (GradientStop &s: stops) {
                if (!s.hasOffset) continue;

                s.offset = std::max(s.offset, highest);
                highest = s.offset;
            }
        }

        size_t nextWithOffset(std::span<const GradientStop> stops, size_t i) {
            while (!stops[i].hasOffset) ++i;

            return i;
        }

        void spreadMissingOffsets(std::span<GradientStop> stops) {
            size_t i = 0;
            while (i + 1 < stops.size()) {
                const size_t j = nextWithOffset(stops, i + 1);
                const size_t gaps = j - i;
                for (size_t k = 1; k < gaps; ++k) {
                    stops[i + k].offset = lerp(stops[i].offset, stops[j].offset, float(k) / float(gaps));
                    stops[i + k].hasOffset = true;
                }
                i = j;
            }
        }

        Color sampleStops(std::span<const GradientStop> stops, float offset) {
            if (offset <= stops.front().offset) return stops.front().color;

            for (size_t i = 1; i < stops.size(); ++i) {
                const GradientStop &lo = stops[i - 1];
                const GradientStop &hi = stops[i];
                if (offset > hi.offset) continue;

                const float span = hi.offset - lo.offset;

                return span > 0.0f ? lerpColor(lo.color, hi.color, (offset - lo.offset) / span) : hi.color;
            }

            return stops.back().color;
        }
    }

    bool parseGradientStops(std::string_view chunk, bool angular, std::vector<GradientStop> &out) {
        const std::vector<std::string_view> words = cssSplitTop(chunk);
        if (words.empty() || words.size() > 3) return false;

        const std::optional<Color> color = Color::parseCSS(words[0]);
        if (!color) return false;

        if (words.size() == 1) {
            out.push_back(GradientStop{*color, 0.0f, 0.0f, false});

            return true;
        }

        for (size_t i = 1; i < words.size(); ++i) {
            GradientStop stop{*color, 0.0f, 0.0f, true};
            if (!parsePosition(words[i], angular, stop)) return false;

            out.push_back(stop);
        }

        return true;
    }

    void resolveStopOffsets(std::span<GradientStop> stops) {
        if (stops.size() < 2) return;

        GradientStop &first = stops.front();
        GradientStop &last = stops.back();
        if (!first.hasOffset) first = GradientStop{first.color, 0.0f, 0.0f, true};

        if (!last.hasOffset) last = GradientStop{last.color, 1.0f, 0.0f, true};

        clampOffsetsMonotonic(stops);
        spreadMissingOffsets(stops);
    }

    void resampleStops(std::span<const GradientStop> stops, std::span<GradientStop> out) {
        const float lo = stops.front().offset;
        const float hi = stops.back().offset;
        for (size_t i = 0; i < out.size(); ++i) {
            const float t = lerp(lo, hi, float(i) / float(out.size() - 1));
            out[i] = GradientStop{i + 1 == out.size() ? stops.back().color : sampleStops(stops, t), t, 0.0f, true};
        }
    }
}
