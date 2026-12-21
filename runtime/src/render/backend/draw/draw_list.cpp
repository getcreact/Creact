#include "render/backend/draw/draw_list.h"

#include "render/backend/draw/opacity.h"
#include "render/backend/draw/outline_emitter.h"
#include "render/backend/draw/paint_overflow.h"
#include "render/node_transform.h"
#include "render/paint_queries.h"

#include <cmath>

namespace creact {
    namespace {
        bool hasArea(const PrimitiveNode &n) {
            return n.layout.w > 0.0f && n.layout.h > 0.0f;
        }
    }

    void DrawList::build(PrimitiveNode *root, const TextureResolver &resolveTexture, GlyphSource *glyphs, float scale,
                         float scaleY) {
        beginFrame(root, glyphs, scale, scaleY);
        resolveTexture_ = &resolveTexture;
        groups_.reserveRootLayer(target());
        beginPass(DrawOffset{}, false);
        walk(root);
        walkTopLayer();
        buffers_.setTransform(Affine2D::identity());
        groups_.wrapInRootLayer(target());
        buffers_.rememberFrameSizes();
        resolveTexture_ = nullptr;
    }

    void DrawList::beginFrame(PrimitiveNode *root, GlyphSource *glyphs, float scale, float scaleY) {
        buffers_.clear();
        buffers_.reserveLikeLastFrame();
        buffers_.setUniformGradients(surface_.features.uniformGradients);
        glyphs_ = glyphs;
        scale_ = scale > 0.0f ? scale : 1.0f;
        scaleY_ = scaleY > 0.0f ? scaleY : scale_;
        buffers_.setLayerSpace(
            layerSpaceFor(surface_.width, surface_.height, scale_, scaleY_, surface_.features.layerFlipV));
        text_.begin(glyphs, scale_, scaleY_);
        if (glyphs) glyphs->beginFrame();

        groups_.beginFrame();
        fixed_.beginFrame(root);
    }

    void DrawList::beginPass(DrawOffset offset, bool hidden) {
        state_ = WalkState{offset, Affine2D::identity(), 1.0f, hidden};
        visibleStack_.assign(1, surface_.viewportRect());
        fixed_.beginPass(surface_.viewportRect());
    }

    void DrawList::applyTransform() {
        Affine2D m = state_.world;
        if (m.isTranslation() && !m.isIdentity()) {
            m.tx = std::round(m.tx * scale_) / scale_;
            m.ty = std::round(m.ty * scaleY_) / scaleY_;
        }

        buffers_.setTransform(m);
    }

    void DrawList::walk(PrimitiveNode *node) {
        if (!node) return;

        if (fixed_.defersToTopLayer(*node)) {
            fixed_.deferToTopLayer(node, state_.offset);

            return;
        }

        const PositionMode position = node->layoutSpec.position;
        if (position == PositionMode::Fixed && node->parent) {
            walkFixed(node);

            return;
        }

        if (position == PositionMode::Sticky) {
            walkSticky(node);

            return;
        }

        paintNode(node);
    }

    void DrawList::paintNode(PrimitiveNode *node) {
        const float own = clampedOpacity(node->paint);
        if (own <= 0.0f) {
            deferTopLayer(*node);

            return;
        }

        if (plainPaint(node->paint) && offscreen(*node)) {
            walkPastOffscreen(*node);

            return;
        }

        const SavedState saved = saveState();
        state_.hidden = visibilityHidden(*node, state_.hidden);
        const float left = node->layout.x - state_.offset.x;
        const float top = node->layout.y - state_.offset.y;
        if (!enterTransform(*node, left, top)) {
            deferTopLayer(*node);

            return;
        }

        const NodeEffects fx = nodeEffects(*node, surface_, groups_);
        const LayerGroups::Group group = openGroup(fx, own);
        const bool visible = hasArea(*node) && !culled(paintBounds(*node, left, top));
        if (visible && !state_.hidden) emitOwnPaint(*node, fx, group, left, top);

        walkChildrenOrDefer(*node, visible);
        if (visible && !state_.hidden && outlineVisible(node->paint)) emitNodeOutline(*node);

        if (group.layered) closeGroup(*node, fx, group, own, left, top);
    }

    bool DrawList::enterTransform(const PrimitiveNode &node, float left, float top) {
        if (node.paint.transform.isIdentity()) return true;

        state_.world = state_.world * ownTransform(node, left, top);

        return state_.world.invertible();
    }

    AffineBounds DrawList::paintBounds(const PrimitiveNode &node, float left, float top) const {
        const float reach = paintOverflow(node);

        return transformedBounds(state_.world, left - reach, top - reach, node.layout.w + 2.0f * reach,
                                 node.layout.h + 2.0f * reach);
    }

    void DrawList::emitNodeOutline(const PrimitiveNode &node) {
        applyTransform();
        emitOutline(node, state_.opacity, state_.offset, buffers_);
    }

    LayerGroups::Group DrawList::openGroup(const NodeEffects &fx, float opacity) {
        if (fx.needsLayer()) {
            LayerGroups::Group group = groups_.begin(buffers_);
            group.effect = true;

            return group;
        }

        if (opacity >= 1.0f) return LayerGroups::Group{};

        if (surface_.canLayer() && groups_.depthLeft()) return groups_.begin(buffers_);

        state_.opacity *= opacity;

        return LayerGroups::Group{};
    }

    void DrawList::emitOwnPaint(PrimitiveNode &node, const NodeEffects &fx, const LayerGroups::Group &group, float left,
                                float top) {
        applyTransform();
        if (fx.backdrop) emitBackdrop(node, placement(left, top), group.layered, target());

        const size_t firstCmd = buffers_.commands().size();
        emitNode(node, fx.dropShadowPaint());
        if (group.effect && fx.blend != BlendMode::Normal) {
            std::vector<DrawCmd> &cmds = buffers_.mutableCommands();
            for (size_t i = firstCmd; i < cmds.size(); ++i) cmds[i].blend = BlendMode::Normal;
        }
    }

    void DrawList::closeGroup(const PrimitiveNode &node, const NodeEffects &fx, const LayerGroups::Group &group,
                              float opacity, float left, float top) {
        if (!group.effect) {
            groups_.end(target(), group, opacity);

            return;
        }

        if (fx.clipPath) applyTransform();

        const LayerEffect effect = groupEffect(node, fx, opacity, placement(left, top), buffers_.transform());
        groups_.end(target(), group, opacity, &effect);
    }

    bool DrawList::offscreen(const PrimitiveNode &n) const {
        if (!hasArea(n)) return true;

        return culled(transformedBounds(state_.world, n.layout.x - state_.offset.x, n.layout.y - state_.offset.y,
                                        n.layout.w, n.layout.h));
    }

    void DrawList::walkPastOffscreen(PrimitiveNode &n) {
        const bool parentHidden = state_.hidden;
        state_.hidden = visibilityHidden(n, parentHidden);
        walkChildrenOrDefer(n, false);
        state_.hidden = parentHidden;
    }

    bool DrawList::culled(const AffineBounds &s) const {
        const AffineBounds &v = visibleStack_.back();

        return s.x1 <= v.x0 || s.y1 <= v.y0 || s.x0 >= v.x1 || s.y0 >= v.y1;
    }
}
