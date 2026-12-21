#include "render/backend/draw/paint_overflow.h"

#include "render/backend/draw/outline_emitter.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        float shadowReach(const ShadowSpec &s) {
            if (!s.present) return 0.0f;

            return std::max(std::fabs(s.offsetX), std::fabs(s.offsetY)) + std::max(s.spread, 0.0f) +
                   std::max(s.blur, 0.0f) * 1.5f;
        }

        float textShadowReach(const PrimitiveNode::Paint &p) {
            if (!p.hasTextShadow()) return 0.0f;

            float reach = 0.0f;
            for (const ShadowSpec &s: p.textShadow()) reach = std::max(reach, shadowReach(s));

            return reach;
        }

        float outerShadowReach(const DecorPaint &decor) {
            float reach = shadowReach(decor.filterDropShadow);
            for (const ShadowSpec &s: decor.boxShadow) {
                if (!s.inset) reach = std::max(reach, shadowReach(s));
            }

            return reach;
        }
    }

    float paintOverflow(const PrimitiveNode &n) {
        const PrimitiveNode::Paint &p = n.paint;
        const float ownReach = std::max(outlineExtent(p), textShadowReach(p));
        if (!p.hasDecor() && !p.hasFilters()) return ownReach;

        const float reach = std::max(ownReach, outerShadowReach(p.decor()));

        return reach + 3.0f * p.filters().effectiveFilter().blur;
    }

    bool plainPaint(const PrimitiveNode::Paint &p) {
        return p.opacity >= 1.0f && p.transform.isIdentity() && !p.hasFilters() && !p.hasDecor() &&
               !p.hasTextShadow() && p.blendMode == BlendMode::Normal && !p.fx.isolate && !outlineVisible(p);
    }
}
