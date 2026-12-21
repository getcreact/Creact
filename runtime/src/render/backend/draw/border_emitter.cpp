#include "render/backend/draw/border_emitter.h"

#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"

#include <algorithm>

namespace creact {
    namespace {
        uint32_t styleCode(BorderStyle s) {
            switch (s) {
                case BorderStyle::Initial:
                case BorderStyle::Solid: return 1;
                case BorderStyle::Dashed: return 2;
                case BorderStyle::Dotted: return 3;
                case BorderStyle::Double: return 4;
                case BorderStyle::Groove: return 5;
                case BorderStyle::Ridge: return 6;
                case BorderStyle::Inset: return 7;
                case BorderStyle::Outset: return 8;
                case BorderStyle::None:
                case BorderStyle::Hidden: break;
            }

            return 0;
        }

        bool hasRadius(const PrimitiveNode::Paint &p) {
            return p.borderRadiusTL > 0.0f || p.borderRadiusTR > 0.0f || p.borderRadiusBR > 0.0f ||
                   p.borderRadiusBL > 0.0f;
        }

        void emitEdge(const DrawRect &edge, const Color &color, float opacity, DrawBuffers &out) {
            if (edge.w <= 0.0f || edge.h <= 0.0f) return;

            out.addBox(filledBox(edge.x, edge.y, edge.w, edge.h, premultiplied(color, opacity)));
        }

        void emitBorderSides(const DrawRect &r, const Borders &borders, float opacity, DrawBuffers &out) {
            const EdgeLine &top = borders.side[0];
            const EdgeLine &right = borders.side[1];
            const EdgeLine &bottom = borders.side[2];
            const EdgeLine &left = borders.side[3];
            const float topH = top.visible() ? std::min(top.width, r.h) : 0.0f;
            const float bottomH = bottom.visible() ? std::min(bottom.width, r.h - topH) : 0.0f;
            const float middleH = r.h - topH - bottomH;
            if (topH > 0.0f) emitEdge(DrawRect{r.x, r.y, r.w, topH}, top.color, opacity, out);

            if (bottomH > 0.0f) emitEdge(DrawRect{r.x, r.y + r.h - bottomH, r.w, bottomH}, bottom.color, opacity, out);

            if (middleH <= 0.0f) return;

            const float leftW = left.visible() ? std::min(left.width, r.w) : 0.0f;
            const float rightW = right.visible() ? std::min(right.width, r.w - leftW) : 0.0f;
            if (leftW > 0.0f) emitEdge(DrawRect{r.x, r.y + topH, leftW, middleH}, left.color, opacity, out);

            if (rightW > 0.0f)
                emitEdge(DrawRect{r.x + r.w - rightW, r.y + topH, rightW, middleH}, right.color, opacity, out);
        }
    }

    void emitSeparateBorders(const PrimitiveNode &n, const Borders &borders, float opacity, DrawOffset offset,
                             DrawBuffers &out) {
        const DrawRect r = nodeRect(n, offset);
        if (!hasRadius(n.paint) && borders.plainSolidSides()) {
            emitBorderSides(r, borders, opacity, out);

            return;
        }

        BoxInstance b = plainBox(r.x, r.y, r.w, r.h);
        setRadii(b, borderBoxRadii(n));
        emitStyledBorder(b, borders.side, opacity, out);
    }

    void emitStyledBorder(BoxInstance b, const EdgeLine (&sides)[4], float opacity, DrawBuffers &out) {
        if (b.w <= 0.0f || b.h <= 0.0f) return;

        b.gradMode = kBoxModeStyledBorder;
        float *widths[4] = {&b.gradStop0, &b.gradStop1, &b.gradStop2, &b.gradStop3};
        float (*colors[4])[4] = {&b.gradColor0, &b.gradColor1, &b.gradColor2, &b.gradColor3};
        uint32_t packed = 0;
        for (size_t i = 0; i < 4; ++i) {
            const bool visible = sides[i].visible();
            *widths[i] = std::max(sides[i].width, 0.0f);
            setColor4(*colors[i], premultiplied(visible ? sides[i].color : kTransparent, opacity));
            packed |= (visible ? styleCode(sides[i].style) : 0u) << (4 * i);
        }

        b.gradDirX = float(packed);
        out.addBox(b);
    }
}
