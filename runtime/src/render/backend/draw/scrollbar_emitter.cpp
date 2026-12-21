#include "render/backend/draw/scrollbar_emitter.h"

#include "layout/scrollbar.h"
#include "render/backend/draw/box_instance.h"
#include "render/backend/draw/opacity.h"

#include <algorithm>

namespace creact {
    namespace {
        struct BarColors {
            Color thumb;
            Color track;
        };

        BarColors defaultColors(const ScrollMotion &m, bool hovered, bool dragged) {
            const float ink = m.darkScheme ? 1.0f : 0.0f;
            float thumbAlpha = m.overlayScrollbars ? 0.45f : 0.32f;
            if (dragged) thumbAlpha += 0.18f;
            else if (hovered) thumbAlpha += 0.12f;

            const float trackAlpha = m.darkScheme ? 0.07f : 0.05f;

            return BarColors{Color{ink, ink, ink, thumbAlpha}, Color{ink, ink, ink, trackAlpha}};
        }

        BarColors colorsFor(const PrimitiveNode &n, ScrollbarAxis axis) {
            const ScrollMotion &m = n.scroll.motion();
            const ScrollStyle &s = n.scroll.style;
            if (s.scrollbarColorSet) return BarColors{s.scrollbarThumb, s.scrollbarTrack};

            return defaultColors(m, includes(m.scrollbarHover, axis), includes(m.scrollbarDrag, axis));
        }

        void addRect(const ScrollbarRect &r, DrawRect box, const Color &c, float radius, float opacity,
                     DrawBuffers &out) {
            if (r.w <= 0.0f || r.h <= 0.0f) return;

            const Color fill = premultiplied(c, opacity);
            if (fill.a <= 0.0f) return;

            out.addBox(filledBox(box.x + r.x, box.y + r.y, r.w, r.h, fill, radius));
        }
    }

    void emitScrollbars(const PrimitiveNode &n, float opacity, DrawOffset offset, DrawBuffers &out) {
        const ScrollMotion &m = n.scroll.motion();
        const float alpha = std::clamp(m.scrollbarAlpha, 0.0f, 1.0f) * opacity;
        if (alpha <= 0.0f) return;

        const ScrollbarAxis axes = scrollbarAxes(&n);
        if (axes == ScrollbarAxis::None) return;

        const DrawRect box = nodeRect(n, offset);
        for (const ScrollbarAxis axis: {ScrollbarAxis::Y, ScrollbarAxis::X}) {
            const ScrollbarGeometry g = scrollbarGeometry(&n, axis);
            if (!g.visible) continue;

            const BarColors c = colorsFor(n, axis);
            const bool engaged = includes(m.scrollbarHover | m.scrollbarDrag, axis);
            if (!m.overlayScrollbars || engaged) addRect(g.track, box, c.track, 0.0f, alpha, out);

            const float cross = axis == ScrollbarAxis::Y ? g.thumb.w : g.thumb.h;
            addRect(g.thumb, box, c.thumb, cross * 0.5f, alpha, out);
        }

        if (axes == (ScrollbarAxis::Y | ScrollbarAxis::X) && !m.overlayScrollbars) {
            const ScrollbarGeometry y = scrollbarGeometry(&n, ScrollbarAxis::Y);
            const ScrollbarGeometry x = scrollbarGeometry(&n, ScrollbarAxis::X);
            const ScrollbarRect corner{y.track.x, x.track.y, y.track.w, x.track.h};
            addRect(corner, box, colorsFor(n, ScrollbarAxis::Y).track, 0.0f, alpha, out);
        }
    }
}
