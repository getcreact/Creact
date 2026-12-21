#ifndef CREACT_RENDER_BACKEND_DRAW_DRAW_LIST_H
#define CREACT_RENDER_BACKEND_DRAW_DRAW_LIST_H

#include "render/affine.h"
#include "render/backend/draw/draw_buffers.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/fixed_layers.h"
#include "render/backend/draw/layer_effects.h"
#include "render/backend/draw/layer_groups.h"
#include "render/backend/draw/node_geometry.h"
#include "render/backend/draw/text_emitter.h"
#include "render/backend/text/glyph_source.h"
#include "render/primitive_node.h"

#include <deque>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class DrawList {
    public:
        using TextureResolver = std::function<void *(std::string_view)>;

        void clear() {
            buffers_.clear();
            groups_.beginFrame();
        }

        void setFeatures(const DrawFeatures &features) { surface_.features = features; }

        void setViewport(float logicalW, float logicalH) {
            surface_.width = logicalW;
            surface_.height = logicalH;
        }

        void build(PrimitiveNode *root, const TextureResolver &resolveTexture, GlyphSource *glyphs, float scale = 1.0f,
                   float scaleY = 0.0f);

        std::span<const DrawCmd> commands() const {
            return std::span<const DrawCmd>(buffers_.commands()).subspan(groups_.firstCommand());
        }

        const std::vector<BoxInstance> &boxes() const { return buffers_.boxes(); }

        const std::vector<TextInstance> &texts() const { return buffers_.texts(); }

        const std::vector<ImageInstance> &images() const { return buffers_.images(); }

        const std::vector<ClipShape> &clipShapes() const { return buffers_.clipShapes(); }

        const std::vector<LayerEffect> &effects() const { return buffers_.effects(); }

        const std::vector<GradientUniforms> &gradients() const { return buffers_.gradients(); }

        const std::vector<LayerRect> &layerRects() const { return buffers_.layerRects(); }

        size_t layerCount() const { return groups_.count(); }

    private:
        struct WalkState {
            DrawOffset offset;
            Affine2D world;
            float opacity = 1.0f;
            bool hidden = false;
        };

        class SavedState {
        public:
            explicit SavedState(DrawList &list) : list_(list), state_(list.state_) {}

            SavedState(const SavedState &) = delete;

            SavedState &operator=(const SavedState &) = delete;

            ~SavedState() { list_.state_ = state_; }

        private:
            DrawList &list_;
            WalkState state_;
        };

        SavedState saveState() { return SavedState{*this}; }

        DrawTarget target() { return DrawTarget{buffers_, surface_}; }

        EffectPlacement placement(float left, float top) const {
            return EffectPlacement{left, top, state_.world, state_.opacity};
        }

        void beginFrame(PrimitiveNode *root, GlyphSource *glyphs, float scale, float scaleY);

        void beginPass(DrawOffset offset, bool hidden);

        void walk(PrimitiveNode *node);

        void paintNode(PrimitiveNode *node);

        bool enterTransform(const PrimitiveNode &node, float left, float top);

        AffineBounds paintBounds(const PrimitiveNode &node, float left, float top) const;

        void emitNodeOutline(const PrimitiveNode &node);

        LayerGroups::Group openGroup(const NodeEffects &fx, float opacity);

        void closeGroup(const PrimitiveNode &node, const NodeEffects &fx, const LayerGroups::Group &group,
                        float opacity, float left, float top);

        void emitOwnPaint(PrimitiveNode &node, const NodeEffects &fx, const LayerGroups::Group &group, float left,
                          float top);

        bool offscreen(const PrimitiveNode &n) const;

        void walkPastOffscreen(PrimitiveNode &n);

        void walkChildrenOrDefer(PrimitiveNode &n, bool visible);

        void walkFixed(PrimitiveNode *node);

        void walkSticky(PrimitiveNode *node);

        void walkEscapingFixed(PrimitiveNode &skipped);

        void deferTopLayer(const PrimitiveNode &node);

        bool culled(const AffineBounds &screen) const;

        void emitNode(PrimitiveNode &node, DropShadowPaint dropShadow);

        void emitText(PrimitiveNode &node, DropShadowPaint dropShadow);

        void emitReplacedContent(const PrimitiveNode &node, void *texture, DropShadowPaint dropShadow);

        void *textureFor(const PrimitiveNode &node) const;

        void walkChildren(PrimitiveNode &node);

        void walkClippedChildren(PrimitiveNode &node);

        void walkInPaintOrder(PrimitiveNode &node);

        void walkChildrenInOrder(PrimitiveNode &node);

        void walkTopLayer();

        void applyTransform();

        DrawBuffers buffers_;
        TextEmitter text_;
        DrawSurface surface_;
        LayerGroups groups_;
        FixedLayers fixed_;
        const TextureResolver *resolveTexture_ = nullptr;
        GlyphSource *glyphs_ = nullptr;
        float scale_ = 1.0f;
        float scaleY_ = 1.0f;
        WalkState state_;
        std::vector<AffineBounds> visibleStack_;
        std::deque<std::vector<PrimitiveNode *>> paintOrderPool_;
        size_t paintOrderDepth_ = 0;
    };
}

#endif
