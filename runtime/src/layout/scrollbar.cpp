#include "layout/scrollbar.h"

#include "layout/scroll_extent.h"
#include "render/node_transform.h"

#include <algorithm>

namespace creact {
    namespace {
        struct ScrollbarSize {
            float thickness;
            float engagedThickness;
            float inset;
            float engagedInset;
        };

        constexpr ScrollbarSize kClassic{15.0f, 15.0f, 3.0f, 2.0f};
        constexpr ScrollbarSize kClassicThin{11.0f, 11.0f, 2.5f, 2.0f};
        constexpr ScrollbarSize kOverlay{8.0f, 11.0f, 1.5f, 2.0f};
        constexpr ScrollbarSize kOverlayThin{6.0f, 8.0f, 1.5f, 2.0f};

        constexpr float kMinThumbLength = 20.0f;
        constexpr float kMinOverflow = 0.5f;
        constexpr float kOverlayHoldSeconds = 1.0f;
        constexpr float kFadeInSeconds = 0.08f;
        constexpr float kFadeOutSeconds = 0.25f;

        const ScrollbarSize &sizeOf(const PrimitiveNode *n) {
            const bool thin = n->scroll.style.scrollbarWidth == ScrollbarWidth::Thin;
            if (n->scroll.motion().overlayScrollbars) return thin ? kOverlayThin : kOverlay;

            return thin ? kClassicThin : kClassic;
        }

        bool engaged(const PrimitiveNode *n, ScrollbarAxis axis) {
            const ScrollMotion &m = n->scroll.motion();

            return includes(m.scrollbarHover | m.scrollbarDrag, axis);
        }

        float offsetOf(const PrimitiveNode *n, ScrollbarAxis axis) {
            return axis == ScrollbarAxis::Y ? n->layout.scrollY : n->layout.scrollX;
        }

        ScrollbarRect trackRect(const PrimitiveNode *n, bool vertical, float thick, float corner) {
            const BorderInsets b = borderInsets(n->paint);
            const float right = n->layout.w - b.right;
            const float bottom = n->layout.h - b.bottom;
            if (vertical) return {right - thick, b.top, thick, std::max(0.0f, bottom - b.top - corner)};

            return {b.left, bottom - thick, std::max(0.0f, right - b.left - corner), thick};
        }

        float cornerLength(const PrimitiveNode *n, ScrollbarAxis axes, bool vertical) {
            const ScrollbarAxis other = vertical ? ScrollbarAxis::X : ScrollbarAxis::Y;

            return includes(axes, other) ? scrollbarThickness(n, other) : 0.0f;
        }

        float trackLengthInside(const ScrollbarRect &track, bool vertical, const ScrollbarSize &size) {
            return std::max(0.0f, (vertical ? track.h : track.w) - 2.0f * size.inset);
        }

        float thumbLength(float trackLength, float viewport, float maxScroll) {
            return std::min(trackLength, std::max(kMinThumbLength, trackLength * viewport / (viewport + maxScroll)));
        }

        struct ThumbSpan {
            float lead;
            float length;
        };

        ThumbSpan thumbSpan(const ScrollbarGeometry &g, float length, float offset) {
            const float lead = g.travelStart + g.travel * std::clamp(offset / g.maxScroll, 0.0f, 1.0f);
            const float overshoot = offset < 0.0f ? -offset : std::max(0.0f, offset - g.maxScroll);
            if (overshoot <= 0.0f) return {lead, length};

            const float shrunk = std::max(length - overshoot, std::min(length, kMinThumbLength) * 0.5f);

            return {offset > 0.0f ? lead + (length - shrunk) : lead, shrunk};
        }

        ScrollbarRect thumbRect(const ScrollbarRect &track, ThumbSpan span, float inset, float thick, bool vertical) {
            const float cross = thick - 2.0f * inset;
            if (vertical) return {track.x + inset, span.lead, cross, span.length};

            return {span.lead, track.y + inset, span.length, cross};
        }

        float fadeToward(float alpha, float target, float dt) {
            if (target > alpha) return std::min(target, alpha + dt / kFadeInSeconds);

            return std::max(target, alpha - dt / kFadeOutSeconds);
        }

        struct Visibility {
            float target;
            bool holding;
        };

        Visibility visibilityOf(const ScrollMotion &m, ScrollbarAxis axes) {
            const bool any = axes != ScrollbarAxis::None;
            const bool engagedNow = m.scrollbarDrag != ScrollbarAxis::None || includes(m.scrollbarHover, axes);
            const bool recentlyScrolled = m.idleSeconds < kOverlayHoldSeconds;
            const bool shown = any && (!m.overlayScrollbars || engagedNow || recentlyScrolled);

            return {shown ? 1.0f : 0.0f, any && m.overlayScrollbars && !engagedNow && recentlyScrolled};
        }
    }

    ScrollbarAxis scrollbarAxes(const PrimitiveNode *n) {
        if (!n || n->overflow != OverflowMode::Scroll || n->scroll.style.scrollbarWidth == ScrollbarWidth::None) {
            return ScrollbarAxis::None;
        }

        ScrollbarAxis axes = ScrollbarAxis::None;
        if (maxScrollY(n) >= kMinOverflow) axes |= ScrollbarAxis::Y;
        if (maxScrollX(n) >= kMinOverflow) axes |= ScrollbarAxis::X;

        return axes;
    }

    float scrollbarThickness(const PrimitiveNode *n, ScrollbarAxis axis) {
        const ScrollbarSize &s = sizeOf(n);

        return engaged(n, axis) ? s.engagedThickness : s.thickness;
    }

    ScrollbarGeometry scrollbarGeometry(const PrimitiveNode *n, ScrollbarAxis axis) {
        return scrollbarGeometryAt(n, axis, n ? offsetOf(n, axis) : 0.0f);
    }

    ScrollbarGeometry scrollbarGeometryAt(const PrimitiveNode *n, ScrollbarAxis axis, float offset) {
        ScrollbarGeometry g;
        g.axis = axis;
        const ScrollbarAxis axes = scrollbarAxes(n);
        if (!includes(axes, axis)) return g;

        const bool vertical = axis == ScrollbarAxis::Y;
        const ScrollbarSize &size = sizeOf(n);
        const float thick = scrollbarThickness(n, axis);
        const float inset = engaged(n, axis) ? size.engagedInset : size.inset;
        g.track = trackRect(n, vertical, thick, cornerLength(n, axes, vertical));
        const float length = trackLengthInside(g.track, vertical, size);
        if (length <= 0.0f || thick <= 2.0f * inset) return g;

        g.visible = true;
        g.maxScroll = vertical ? maxScrollY(n) : maxScrollX(n);
        const float thumb = thumbLength(length, vertical ? n->layout.h : n->layout.w, g.maxScroll);
        g.travelStart = (vertical ? g.track.y : g.track.x) + size.inset;
        g.travel = length - thumb;
        g.thumb = thumbRect(g.track, thumbSpan(g, thumb, offset), inset, thick, vertical);

        return g;
    }

    ScrollbarHit hitScrollbar(const PrimitiveNode *n, float localX, float localY) {
        for (const ScrollbarAxis axis: {ScrollbarAxis::Y, ScrollbarAxis::X}) {
            const ScrollbarGeometry g = scrollbarGeometry(n, axis);
            if (!g.visible || !g.track.contains(localX, localY)) continue;

            const bool onThumb = axis == ScrollbarAxis::Y ? localY >= g.thumb.y && localY < g.thumb.y + g.thumb.h
                                                          : localX >= g.thumb.x && localX < g.thumb.x + g.thumb.w;

            return ScrollbarHit{axis, onThumb ? ScrollbarPart::Thumb : ScrollbarPart::Track};
        }

        return ScrollbarHit{};
    }

    float scrollOffsetForThumb(const ScrollbarGeometry &g, float thumbStart) {
        if (g.travel <= 0.0f) return 0.0f;

        return std::clamp((thumbStart - g.travelStart) / g.travel, 0.0f, 1.0f) * g.maxScroll;
    }

    bool tickScrollbar(PrimitiveNode *n, float dt) {
        ScrollMotion &m = n->scroll.editMotion();
        const float before = m.scrollbarAlpha;
        const auto [target, holding] = visibilityOf(m, scrollbarAxes(n));
        if (!m.overlayScrollbars) {
            m.scrollbarAlpha = target;
        } else if (dt > 0.0f) {
            m.scrollbarAlpha = fadeToward(m.scrollbarAlpha, target, dt);
        }

        return m.scrollbarAlpha != before || m.scrollbarAlpha != target || holding;
    }
}
