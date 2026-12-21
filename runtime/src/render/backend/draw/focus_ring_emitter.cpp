#include "render/backend/draw/focus_ring_emitter.h"

#include "render/backend/draw/outline_emitter.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        using Paint = PrimitiveNode::Paint;

        constexpr float kRingReach = 3.0f;
        constexpr float kStandardOuterWidth = 2.0f;
        constexpr float kStandardInnerWidth = 1.0f;
        constexpr float kMacRingAlpha = 0.5f;
        constexpr Color kStandardDarkStroke{0.0f, 0.0f, 0.0f, 0.894f};
        constexpr Color kStandardLightStroke{1.0f, 1.0f, 1.0f, 1.0f};
        constexpr Color kStandardDarkInner{0.0f, 0.0f, 0.0f, 0.702f};
        constexpr Color kStandardLightInner{1.0f, 1.0f, 1.0f, 0.702f};

        struct RingStroke {
            float grow = 0.0f;
            float width = 0.0f;
            Color color;
        };

        struct RingStrokes {
            RingStroke outer;
            std::optional<RingStroke> inner;
        };

        RingStrokes standardStrokes(const Color &outer, const Color &inner) {
            return RingStrokes{
                RingStroke{kRingReach, kStandardOuterWidth, outer},
                RingStroke{kStandardInnerWidth, kStandardInnerWidth, inner}
            };
        }

        RingStrokes macStrokes(const Color &accent) {
            return RingStrokes{RingStroke{kRingReach, kRingReach, Color{accent.r, accent.g, accent.b, kMacRingAlpha}}};
        }

        RingStrokes platformStrokes(const Paint &p) {
            switch (p.fx.focusRing) {
                case FocusRing::StandardDark: return standardStrokes(kStandardLightStroke, kStandardDarkInner);
                case FocusRing::Mac: return macStrokes(p.fx.accent);
                case FocusRing::StandardLight: break;
            }

            return standardStrokes(kStandardDarkStroke, kStandardLightInner);
        }

        RingStrokes strokesFor(const Paint &p) {
            RingStrokes strokes = platformStrokes(p);
            if (p.outlineColorSet) strokes.outer.color = p.outlineColor;

            return strokes;
        }

        void emitStroke(const PrimitiveNode &node, const RingStroke &stroke, float opacity, DrawOffset offset,
                        DrawBuffers &out) {
            emitOutlineRing(node, node.paint.outlineOffset + stroke.grow, stroke.width, stroke.color, opacity, offset,
                            out);
        }
    }

    bool showsFocusRing(const Paint &p) {
        return p.outlineStyle == OutlineMode::Auto || (p.focusVisible && !p.outlineStyleSet);
    }

    float focusRingExtent(const Paint &p) {
        return std::max(0.0f, p.outlineOffset + kRingReach);
    }

    void emitFocusRing(const PrimitiveNode &node, float opacity, DrawOffset offset, DrawBuffers &out) {
        const RingStrokes strokes = strokesFor(node.paint);
        emitStroke(node, strokes.outer, opacity, offset, out);
        if (strokes.inner) emitStroke(node, *strokes.inner, opacity, offset, out);
    }
}
