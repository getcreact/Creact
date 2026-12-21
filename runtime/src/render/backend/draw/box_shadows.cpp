#include "render/backend/draw/box_shadows.h"

#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"
#include "render/backend/draw/shadow_blur.h"

#include <algorithm>

namespace creact {
    namespace {
        bool anyInsetShadow(const PrimitiveNode::Paint &p) {
            return std::ranges::any_of(p.decor().boxShadow, [](const ShadowSpec &s) { return s.present && s.inset; });
        }

        void emitOuterShadow(const PrimitiveNode &n, const ShadowSpec &sh, float opacity, DrawOffset offset,
                             DrawBuffers &out) {
            const DrawRect r = nodeRect(n, offset);
            BoxInstance b = plainBox(r.x + sh.offsetX - sh.spread, r.y + sh.offsetY - sh.spread, r.w + sh.spread * 2.0f,
                                     r.h + sh.spread * 2.0f);
            if (b.w <= 0.0f || b.h <= 0.0f) return;

            setGrownRadii(b, borderBoxRadii(n), sh.spread);
            setFill(b, premultipliedShadow(sh, opacity));
            b.gradMode = kBoxModeOuterShadow;
            b.blur = clampShadowBlur(sh.blur, kMaxBoxShadowBlur);
            out.addBox(b);
        }

        BoxRadii paddingRadii(const BoxRadii &outer, float top, float right, float bottom, float left) {
            return BoxRadii{
                std::max(0.0f, outer[0] - std::max(left, top)), std::max(0.0f, outer[1] - std::max(right, top)),
                std::max(0.0f, outer[2] - std::max(right, bottom)), std::max(0.0f, outer[3] - std::max(left, bottom))
            };
        }

        BoxInstance paddingBox(const PrimitiveNode &n, const Borders &borders, DrawOffset offset) {
            const DrawRect r = nodeRect(n, offset);
            const float top = borders.side[0].width;
            const float right = borders.side[1].width;
            const float bottom = borders.side[2].width;
            const float left = borders.side[3].width;
            BoxInstance b = plainBox(r.x + left, r.y + top, r.w - left - right, r.h - top - bottom);
            setRadii(b, paddingRadii(borderBoxRadii(n), top, right, bottom, left));

            return b;
        }

        void emitInsetShadow(const BoxInstance &padding, const ShadowSpec &sh, float opacity, DrawBuffers &out) {
            if (padding.w <= 0.0f || padding.h <= 0.0f) return;

            BoxInstance b = padding;
            setFill(b, premultipliedShadow(sh, opacity));
            b.gradMode = kBoxModeInsetShadow;
            b.gradDirX = sh.offsetX;
            b.gradDirY = sh.offsetY;
            b.gradStop0 = sh.spread;
            b.gradStop1 = clampShadowBlur(sh.blur, kMaxBoxShadowBlur);
            out.addBox(b);
        }
    }

    bool anyBoxShadow(const PrimitiveNode::Paint &p) {
        return std::ranges::any_of(p.decor().boxShadow, [](const ShadowSpec &s) { return s.present; });
    }

    void emitOuterShadows(const PrimitiveNode &n, bool castsDropShadow, float opacity, DrawOffset offset,
                          DrawBuffers &out) {
        const DecorPaint &decor = n.paint.decor();
        if (castsDropShadow) emitOuterShadow(n, decor.filterDropShadow, opacity, offset, out);

        for (size_t i = kMaxShadows; i-- > 0;) {
            const ShadowSpec &sh = decor.boxShadow[i];
            if (sh.present && !sh.inset) emitOuterShadow(n, sh, opacity, offset, out);
        }
    }

    void emitInsetShadows(const PrimitiveNode &n, const Borders &borders, float opacity, DrawOffset offset,
                          DrawBuffers &out) {
        if (!anyInsetShadow(n.paint)) return;

        const BoxInstance padding = paddingBox(n, borders, offset);
        for (size_t i = kMaxShadows; i-- > 0;) {
            const ShadowSpec &sh = n.paint.decor().boxShadow[i];
            if (sh.present && sh.inset) emitInsetShadow(padding, sh, opacity, out);
        }
    }
}
