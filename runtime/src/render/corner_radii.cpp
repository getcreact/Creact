#include "render/corner_radii.h"

#include <algorithm>

namespace creact {
    namespace {
        struct CornerReach {
            float x = 0.0f;
            float y = 0.0f;
            float radius = 0.0f;

            bool rounds() const { return x < radius && y < radius; }
        };

        float fitOf(float side, float sum) {
            return sum > side ? std::max(0.0f, side) / sum : 1.0f;
        }

        bool insideCornerArc(const CornerReach &c) {
            const float dx = c.radius - c.x;
            const float dy = c.radius - c.y;

            return dx * dx + dy * dy <= c.radius * c.radius;
        }
    }

    void scaleCornerRadii(std::span<float, 4> radii, float w, float h) {
        for (float &r: radii) r = std::max(0.0f, r);

        const float fit = std::min(
            {fitOf(w, radii[0] + radii[1]), fitOf(h, radii[1] + radii[2]), fitOf(w, radii[2] + radii[3]),
             fitOf(h, radii[3] + radii[0])});
        for (float &r: radii) r *= fit;
    }

    bool cornerRadiiContain(std::span<const float, 4> radii, float w, float h, float x, float y) {
        const CornerReach corners[4] = {
            {x, y, radii[0]}, {w - x, y, radii[1]}, {w - x, h - y, radii[2]}, {x, h - y, radii[3]}
        };
        for (const CornerReach &c: corners) {
            if (c.rounds()) return insideCornerArc(c);
        }

        return true;
    }
}
