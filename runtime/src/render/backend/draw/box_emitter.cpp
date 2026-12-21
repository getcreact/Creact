#include "render/backend/draw/box_emitter.h"

#include "render/backend/draw/border_emitter.h"
#include "render/backend/draw/box_gradient.h"
#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/box_paint.h"
#include "render/backend/draw/box_shadows.h"
#include "render/backend/draw/opacity.h"
#include "render/style/gradient/gradient_resolve.h"

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        bool hasGradient(const Paint &p) {
            return p.decor().backgroundGradient.valid();
        }

        bool drawsReplacedContent(PrimitiveType type) {
            return type == PrimitiveType::Image || type == PrimitiveType::Sprite || type == PrimitiveType::Svg;
        }

        bool paintsSurface(const Paint &p, const Color &fill, const Borders &borders) {
            return fill.a > 0.0f || borders.any() || hasGradient(p);
        }

        bool hasDropShadowShape(const PrimitiveNode &n, bool surface) {
            return surface || !n.children.empty();
        }

        bool castsBoxDropShadow(const PrimitiveNode &n, DropShadowPaint dropShadow, bool surface) {
            return dropShadow == DropShadowPaint::PerShape && n.paint.decor().filterDropShadow.present &&
                   !drawsReplacedContent(n.type) && hasDropShadowShape(n, surface);
        }

        bool boxPaintVisible(const PrimitiveNode &n, bool surface, bool castsDropShadow) {
            return surface || anyBoxShadow(n.paint) || castsDropShadow;
        }

        bool drawsSeparateBorders(const Borders &borders) {
            return borders.any() && !borders.uniformSolid();
        }

        void setUniformBorder(BoxInstance &b, const Borders &borders, float opacity) {
            if (!borders.uniformSolid() || !borders.side[0].visible()) return;

            b.borderWidth = borders.side[0].width;
            setBorderColor(b, premultiplied(borders.side[0].color, opacity));
        }

        void emitGradientBody(const PrimitiveNode &n, BoxInstance &b, float opacity, DrawBuffers &out) {
            ResolvedGradient g = resolveGradient(n.paint.decor().backgroundGradient, b.w, b.h);
            if (!fitsInstanceGradient(g) && !out.uniformGradients()) resampleGradient(g, kInstanceGradientStops);

            setGradient(b, g, opacity);
            if (fitsInstanceGradient(g)) out.addBox(b);
            else out.addGradientBox(b, gradientTable(g, opacity));
        }

        void emitBody(const PrimitiveNode &n, const Borders &borders, const Color &fill, float opacity,
                      DrawOffset offset, DrawBuffers &out) {
            const DrawRect r = nodeRect(n, offset);
            BoxInstance b = plainBox(r.x, r.y, r.w, r.h);
            setRadii(b, borderBoxRadii(n));
            setUniformBorder(b, borders, opacity);
            setFill(b, premultiplied(fill, opacity));
            if (hasGradient(n.paint)) emitGradientBody(n, b, opacity, out);
            else if (fill.a > 0.0f || b.borderWidth > 0.0f) out.addBox(b);
        }
    }

    bool paintsBox(const PrimitiveNode &n) {
        const Paint &p = n.paint;
        const bool surface = paintsSurface(p, backgroundFill(p), resolveBorders(p));

        return boxPaintVisible(n, surface, castsBoxDropShadow(n, DropShadowPaint::PerShape, surface));
    }

    void emitBox(const PrimitiveNode &n, float opacity, DrawOffset offset, DrawBuffers &out,
                 DropShadowPaint dropShadow) {
        const Paint &p = n.paint;
        const Color fill = backgroundFill(p);
        const Borders borders = resolveBorders(p);
        const bool surface = paintsSurface(p, fill, borders);
        const bool castsDropShadow = castsBoxDropShadow(n, dropShadow, surface);
        if (!boxPaintVisible(n, surface, castsDropShadow)) return;

        emitOuterShadows(n, castsDropShadow, opacity, offset, out);
        emitBody(n, borders, fill, opacity, offset, out);
        emitInsetShadows(n, borders, opacity, offset, out);
        if (drawsSeparateBorders(borders)) emitSeparateBorders(n, borders, opacity, offset, out);
    }
}
