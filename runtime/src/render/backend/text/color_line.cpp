#include "render/backend/text/color_line.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        float wrapped(float value, float period) {
            const float r = std::fmod(value, period);

            return r < 0.0f ? r + period : r;
        }

        LayerPixel mix(const LayerPixel &a, const LayerPixel &b, float t) {
            return LayerPixel{
                a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t
            };
        }
    }

    float ColorLine::extended(float t) const {
        const float first = stops.front().offset;
        const float span = stops.back().offset - first;
        if (span <= 0.0f || extend == ColorLineExtend::Pad) return t;

        if (extend == ColorLineExtend::Repeat) return first + wrapped(t - first, span);

        const float u = wrapped(t - first, 2.0f * span);

        return first + (u > span ? 2.0f * span - u : u);
    }

    LayerPixel ColorLine::between(float t) const {
        if (t <= stops.front().offset) return stops.front().color;

        if (t >= stops.back().offset) return stops.back().color;

        const auto next = std::ranges::upper_bound(stops, t, {}, &ColorStop::offset);
        const ColorStop &hi = *next;
        const ColorStop &lo = *std::prev(next);
        const float gap = hi.offset - lo.offset;

        return gap > 0.0f ? mix(lo.color, hi.color, (t - lo.offset) / gap) : hi.color;
    }

    LayerPixel ColorLine::at(float t) const {
        if (stops.empty() || !std::isfinite(t)) return LayerPixel{};

        return between(extended(t));
    }
}
