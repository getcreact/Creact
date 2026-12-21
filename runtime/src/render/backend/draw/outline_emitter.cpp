#include "render/backend/draw/outline_emitter.h"

#include "render/backend/draw/border_emitter.h"
#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/focus_ring_emitter.h"
#include "render/backend/draw/opacity.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        std::optional<BoxInstance> grownOutlineBox(const PrimitiveNode &n, float grow, DrawOffset offset) {
            const DrawRect r = nodeRect(n, offset);
            BoxInstance b = plainBox(r.x - grow, r.y - grow, r.w + grow * 2.0f, r.h + grow * 2.0f);
            if (b.w <= 0.0f || b.h <= 0.0f) return std::nullopt;

            setGrownRadii(b, borderBoxRadii(n), grow);

            return b;
        }

        float ringWidth(float width, const BoxInstance &ring) {
            return std::min(width, std::min(ring.w, ring.h) * 0.5f);
        }

        bool drawsStyledOutline(const Paint &p) {
            return p.outlineStyle == OutlineMode::Other && p.fx.outlineStyle != BorderStyle::Solid;
        }

        void emitStyledOutline(const PrimitiveNode &n, float grow, float opacity, DrawOffset offset, DrawBuffers &out) {
            const std::optional<BoxInstance> b = grownOutlineBox(n, grow, offset);
            if (!b) return;

            const EdgeLine side{ringWidth(n.paint.outlineWidth, *b), outlineColor(n.paint), n.paint.fx.outlineStyle};
            const EdgeLine sides[4] = {side, side, side, side};
            emitStyledBorder(*b, sides, opacity, out);
        }
    }

    bool outlineVisible(const Paint &p) {
        if (showsFocusRing(p)) return true;

        return p.outlineStyle != OutlineMode::None && p.outlineWidth > 0.0f && outlineColor(p).a > 0.0f;
    }

    Color outlineColor(const Paint &p) {
        return p.outlineColorSet ? p.outlineColor : p.textColor;
    }

    float outlineExtent(const Paint &p) {
        if (showsFocusRing(p)) return focusRingExtent(p);

        return outlineVisible(p) ? std::max(0.0f, p.outlineOffset + p.outlineWidth) : 0.0f;
    }

    void emitOutline(const PrimitiveNode &n, float opacity, DrawOffset offset, DrawBuffers &out) {
        const Paint &p = n.paint;
        if (showsFocusRing(p)) {
            emitFocusRing(n, opacity, offset, out);

            return;
        }

        if (!outlineVisible(p)) return;

        const float grow = p.outlineOffset + p.outlineWidth;
        if (drawsStyledOutline(p)) emitStyledOutline(n, grow, opacity, offset, out);
        else emitOutlineRing(n, grow, p.outlineWidth, outlineColor(p), opacity, offset, out);
    }

    void emitOutlineRing(const PrimitiveNode &n, float grow, float width, const Color &color, float opacity,
                         DrawOffset offset, DrawBuffers &out) {
        std::optional<BoxInstance> ring = grownOutlineBox(n, grow, offset);
        if (!ring) return;

        ring->borderWidth = ringWidth(width, *ring);
        setBorderColor(*ring, premultiplied(color, opacity));
        out.addBox(*ring);
    }
}
