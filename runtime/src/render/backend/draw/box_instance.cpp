#include "render/backend/draw/box_instance.h"

#include "render/corner_radii.h"
#include "render/primitive_node.h"

#include <algorithm>

namespace creact {
    namespace {
        float grownRadius(float radius, float grow) {
            return radius > 0.0f ? std::max(0.0f, radius + grow) : 0.0f;
        }

        bool uniform(const BoxRadii &r) {
            return r[0] == r[1] && r[0] == r[2] && r[0] == r[3];
        }
    }

    BoxInstance plainBox(float x, float y, float w, float h) {
        BoxInstance b{};
        b.x = x;
        b.y = y;
        b.w = w;
        b.h = h;
        b.gradStop0 = 1.0f;
        b.gradStop1 = 1.0f;
        b.gradStop2 = 1.0f;
        b.gradStop3 = 1.0f;

        return b;
    }

    BoxInstance filledBox(float x, float y, float w, float h, const Color &premultipliedFill, float radius) {
        BoxInstance b = plainBox(x, y, w, h);
        setFill(b, premultipliedFill);
        b.radius = radius;
        b.radTL = b.radTR = b.radBR = b.radBL = radius;

        return b;
    }

    BoxInstance waveLineBox(float x, float y, float w, float h, const WaveLine &wave) {
        BoxInstance b = plainBox(x, y, w, h);
        b.gradMode = kBoxModeWaveLine;
        b.gradDirX = wave.amplitude;
        b.gradDirY = wave.wavelength;
        b.gradStop0 = wave.thickness;

        return b;
    }

    void setFill(BoxInstance &b, const Color &premultipliedColor) {
        b.fillR = premultipliedColor.r;
        b.fillG = premultipliedColor.g;
        b.fillB = premultipliedColor.b;
        b.fillA = premultipliedColor.a;
    }

    void setBorderColor(BoxInstance &b, const Color &premultipliedColor) {
        b.bordR = premultipliedColor.r;
        b.bordG = premultipliedColor.g;
        b.bordB = premultipliedColor.b;
        b.bordA = premultipliedColor.a;
    }

    void setColor4(float (&dst)[4], const Color &c) {
        dst[0] = c.r;
        dst[1] = c.g;
        dst[2] = c.b;
        dst[3] = c.a;
    }

    void setRadii(BoxInstance &b, const BoxRadii &r) {
        b.radius = uniform(r) ? r[0] : 0.0f;
        b.radTL = std::max(r[0], 0.0f);
        b.radTR = std::max(r[1], 0.0f);
        b.radBR = std::max(r[2], 0.0f);
        b.radBL = std::max(r[3], 0.0f);
    }

    void setGrownRadii(BoxInstance &b, const BoxRadii &r, float grow) {
        setRadii(b,
                 BoxRadii{
                     grownRadius(r[0], grow), grownRadius(r[1], grow), grownRadius(r[2], grow), grownRadius(r[3], grow)
                 });
    }

    BoxRadii borderBoxRadii(const PrimitiveNode &n) {
        const PrimitiveNode::Paint &p = n.paint;
        BoxRadii radii = {p.borderRadiusTL, p.borderRadiusTR, p.borderRadiusBR, p.borderRadiusBL};
        scaleCornerRadii(radii, n.layout.w, n.layout.h);

        return radii;
    }
}
