#include "render/backend/draw/box_gradient.h"

#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr Color kOpaqueWhite{1.0f, 1.0f, 1.0f, 1.0f};

        void setGradientDirection(BoxInstance &b, const ResolvedGradient &g) {
            switch (g.mode) {
                case GradientMode::Linear:
                    b.gradDirX = g.dir[0];
                    b.gradDirY = g.dir[1];
                    return;
                case GradientMode::Radial:
                    b.gradDirX = g.invRadius[0];
                    b.gradDirY = g.invRadius[1];
                    return;
                default:
                    b.gradDirX = g.startAngle;
                    b.gradDirY = 0.0f;
                    return;
            }
        }

        void setGradientShape(BoxInstance &b, const ResolvedGradient &g) {
            b.gradMode = float(static_cast<uint8_t>(g.mode));
            b.gradStopCount = float(g.count) * (g.repeating ? -1.0f : 1.0f);
            setGradientDirection(b, g);
            b.gradCenterX = g.center[0];
            b.gradCenterY = g.center[1];
        }

        void setInstanceStops(BoxInstance &b, const ResolvedGradient &g, float opacity) {
            float *offsets[kInstanceGradientStops] = {&b.gradStop0, &b.gradStop1, &b.gradStop2, &b.gradStop3};
            float (*colors[kInstanceGradientStops])[4] = {&b.gradColor0, &b.gradColor1, &b.gradColor2, &b.gradColor3};
            for (size_t i = 0; i < kInstanceGradientStops; ++i) {
                const size_t from = std::min(i, g.count - 1);
                *offsets[i] = i < g.count ? g.offsets[i] : 1.0f;
                setColor4(*colors[i], premultiplied(g.colors[from], opacity));
            }
        }
    }

    bool fitsInstanceGradient(const ResolvedGradient &g) {
        return g.count <= kInstanceGradientStops;
    }

    void setGradient(BoxInstance &b, const ResolvedGradient &g, float opacity) {
        setGradientShape(b, g);
        if (fitsInstanceGradient(g)) setInstanceStops(b, g, opacity);
        else setColor4(b.gradColor0, kOpaqueWhite);
    }

    GradientUniforms gradientTable(const ResolvedGradient &g, float opacity) {
        GradientUniforms u;
        u.info[0] = float(g.count);
        for (size_t i = 0; i < g.count; ++i) {
            setColor4(u.colors[i], premultiplied(g.colors[i], opacity));
            u.offsets[i / 4][i % 4] = g.offsets[i];
        }

        return u;
    }
}
