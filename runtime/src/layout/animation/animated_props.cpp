#include "layout/animation/animated_props.h"

#include "layout/animation/animated_length.h"
#include "layout/animation/animated_prop_kinds.h"
#include "layout/animation/transform_style.h"
#include "layout/paint/border_geometry.h"
#include "render/node_transform.h"

#include <yoga/Yoga.h>

#include <algorithm>

namespace creact {
    namespace {
        using P = AnimatableProp;
        using Paint = PrimitiveNode::Paint;

        const ShadowList &readShadows(const Paint &p, P prop) {
            return prop == P::BoxShadow ? p.decor().boxShadow : p.textShadow();
        }

        ShadowList &editShadows(Paint &p, P prop) {
            return prop == P::BoxShadow ? p.editDecor().boxShadow : p.editTextShadow();
        }

        AnimatedValue sideWidthValue(const Paint &p, BorderSide side) {
            AnimatedValue v;
            const float width = p.*kBorderSideWidth[static_cast<size_t>(side)];
            v.present = width >= 0.0f;
            v.scalar = v.present ? width : p.borderWidth;

            return v;
        }

        AnimatedValue transformPartValue(const TransformParts &tp, P prop) {
            AnimatedValue v;
            switch (prop) {
                case P::Transform: v.transform = tp.transform; break;
                case P::Translate:
                    v.present = tp.hasTranslate;
                    v.lp[0] = tp.translateX;
                    v.lp[1] = tp.translateY;
                    break;
                case P::Rotate:
                    v.present = tp.hasRotate;
                    v.scalar = tp.rotate;
                    break;
                case P::Scale:
                    v.present = tp.hasScale;
                    v.scalar = tp.scaleX;
                    v.scalar2 = tp.scaleY;
                    break;
                case P::TransformOrigin:
                    v.lp[0] = tp.originX;
                    v.lp[1] = tp.originY;
                    break;
                default: break;
            }

            return v;
        }

        bool isTransformPart(P prop) {
            return prop == P::Transform || prop == P::Translate || prop == P::Rotate || prop == P::Scale ||
                   prop == P::TransformOrigin;
        }

        AnimatedValue scalarValue(const PrimitiveNode *node, P prop) {
            const Paint &p = node->paint;
            AnimatedValue v;
            switch (prop) {
                case P::Opacity: v.scalar = p.opacity; break;
                case P::BorderRadius: std::ranges::copy(p.borderRadiusSpec, std::begin(v.corners)); break;
                case P::BorderWidth: v.scalar = p.borderWidth; break;
                case P::FlexGrow: v.scalar = node->yoga ? YGNodeStyleGetFlexGrow(node->yoga) : 0.0f; break;
                case P::FlexShrink: v.scalar = node->yoga ? YGNodeStyleGetFlexShrink(node->yoga) : 0.0f; break;
                default: break;
            }

            return v;
        }

        void writeTransformPart(TransformParts &tp, P prop, const AnimatedValue &v) {
            switch (prop) {
                case P::Transform: tp.transform = v.transform; break;
                case P::Translate:
                    tp.hasTranslate = v.present;
                    tp.translateX = v.lp[0];
                    tp.translateY = v.lp[1];
                    break;
                case P::Rotate:
                    tp.hasRotate = v.present;
                    tp.rotate = v.scalar;
                    break;
                case P::Scale:
                    tp.hasScale = v.present;
                    tp.scaleX = v.scalar;
                    tp.scaleY = v.scalar2;
                    break;
                case P::TransformOrigin:
                    tp.originX = v.lp[0];
                    tp.originY = v.lp[1];
                    break;
                default: break;
            }
        }

        void writeScalar(PrimitiveNode *node, P prop, const AnimatedValue &v) {
            switch (prop) {
                case P::Opacity: node->paint.opacity = v.scalar; break;
                case P::BorderRadius: writeCornerRadii(node, v.corners); break;
                case P::BorderWidth: writeBorderWidth(node, v.scalar); break;
                case P::FlexGrow:
                    if (node->yoga) YGNodeStyleSetFlexGrow(node->yoga, v.scalar);
                    break;
                case P::FlexShrink:
                    if (node->yoga) YGNodeStyleSetFlexShrink(node->yoga, v.scalar);
                    break;
                default: break;
            }
        }
    }

    AnimatedValue readAnimatedProp(const PrimitiveNode *node, AnimatableProp prop) {
        const Paint &p = node->paint;
        if (const LengthAccess la = lengthAccessOf(prop); la.isLength())
            return node->yoga ? readAnimatedLength(node->yoga, la) : AnimatedValue{};

        if (const auto color = paintColorOf(prop)) {
            AnimatedValue v;
            v.color = p.*color;

            return v;
        }

        if (isShadowProp(prop)) {
            AnimatedValue v;
            std::ranges::copy(readShadows(p, prop), std::begin(v.shadows));

            return v;
        }

        if (const auto side = borderSideOf(prop)) return sideWidthValue(p, *side);

        if (isTransformPart(prop)) return transformPartValue(p.transformParts(), prop);

        return scalarValue(node, prop);
    }

    bool sharesShorthandSlot(AnimatableProp prop) {
        return lengthAccessOf(prop).sharesShorthandSlot();
    }

    void writeAnimatedProp(PrimitiveNode *node, AnimatableProp prop, const AnimatedValue &v) {
        Paint &p = node->paint;
        if (const LengthAccess la = lengthAccessOf(prop); la.isLength()) {
            if (node->yoga) writeAnimatedLength(node->yoga, la, v);
        } else if (const auto color = paintColorOf(prop)) {
            p.*color = v.color;
        } else if (isShadowProp(prop)) {
            std::ranges::copy(v.shadows, editShadows(p, prop).begin());
        } else if (const auto side = borderSideOf(prop)) {
            writeBorderSideWidth(node, *side, v.present ? v.scalar : kUnsetSideWidth);
        } else if (isTransformPart(prop)) {
            writeTransformPart(p.editTransformParts(), prop, v);
            recomposeNodeTransform(node);
        } else {
            writeScalar(node, prop, v);
        }
    }
}
