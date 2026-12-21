#ifndef CREACT_RENDER_BACKEND_DRAW_DRAW_BUFFERS_H
#define CREACT_RENDER_BACKEND_DRAW_DRAW_BUFFERS_H

#include "render/affine.h"
#include "render/backend/draw/draw_instances.h"
#include "render/backend/draw/draw_types.h"
#include "render/backend/draw/instance_bounds.h"
#include "render/backend/draw/layer_rect.h"

#include <vector>

namespace creact {
    class DrawBuffers {
    public:
        void clear();

        void reserveLikeLastFrame();

        void rememberFrameSizes();

        const std::vector<DrawCmd> &commands() const { return cmds_; }

        const std::vector<BoxInstance> &boxes() const { return boxes_; }

        const std::vector<TextInstance> &texts() const { return texts_; }

        const std::vector<ImageInstance> &images() const { return images_; }

        const std::vector<ClipShape> &clipShapes() const { return shapes_; }

        const std::vector<LayerEffect> &effects() const { return effects_; }

        const std::vector<GradientUniforms> &gradients() const { return gradients_; }

        const std::vector<LayerRect> &layerRects() const { return layers_; }

        std::vector<DrawCmd> &mutableCommands() { return cmds_; }

        std::vector<BoxInstance> &mutableBoxes() { return boxes_; }

        std::vector<TextInstance> &mutableTexts() { return texts_; }

        std::vector<ImageInstance> &mutableImages() { return images_; }

        std::vector<GradientUniforms> &mutableGradients() { return gradients_; }

        void setLayerSpace(const LayerSpace &space) { space_ = space; }

        const LayerSpace &layerSpace() const { return space_; }

        void setTransform(const Affine2D &m) { transform_ = m; }

        const Affine2D &transform() const { return transform_; }

        void setUniformGradients(bool enabled) { uniformGradients_ = enabled; }

        bool uniformGradients() const { return uniformGradients_; }

        const ClipRect *clipBounds() const { return clipStack_.empty() ? nullptr : &clipStack_.back(); }

        void addBox(const BoxInstance &box);

        void addGradientBox(const BoxInstance &box, const GradientUniforms &gradient);

        int addEffect(const LayerEffect &effect);

        void addBackdrop(const ClipRect &bounds, int effect);

        size_t textCount() const { return texts_.size(); }

        void addText(const TextInstance &text) { push(texts_, text); }

        void closeTextRun(size_t first, DrawKind kind, float shadowBlur);

        void addImage(const ImageInstance &image, DrawKind kind, void *texture, float shadowBlur,
                      BlendMode blend = BlendMode::Normal);

        void beginClip(const ClipRect &clip) { beginClip(clip, {0.0f, 0.0f, 0.0f, 0.0f}); }

        void beginClip(const ClipRect &clip, const float (&radii)[4]);

        void endClip();

        size_t clipDepth() const { return clipStack_.size(); }

        struct SuspendedClips {
            std::vector<DrawCmd> cmds;
            std::vector<ClipRect> bounds;
        };

        SuspendedClips suspendClips(size_t depth);

        void resumeClips(const SuspendedClips &clips);

        size_t beginLayer();

        void endLayer(size_t beginIndex, const ClipRect &bounds, const LayerRect &rect, float opacity, bool flipV,
                      int effect = -1);

        void dropLayer(size_t beginIndex);

    private:
        static DrawCmd commandFor(DrawKind kind, size_t first = 0, size_t count = 0, void *texture = nullptr,
                                  float shadowBlur = 0.0f);

        void mergeIntoPrevious(size_t index);

        struct FrameSizes {
            size_t cmds = 0;
            size_t boxes = 0;
            size_t texts = 0;
            size_t images = 0;
        };

        template<typename Instance>
        size_t push(std::vector<Instance> &list, const Instance &inst) {
            list.push_back(inst);
            if (!transform_.isIdentity()) setInstanceTransform(list.back(), transform_);

            return list.size() - 1;
        }

        std::vector<DrawCmd> cmds_;
        std::vector<BoxInstance> boxes_;
        std::vector<TextInstance> texts_;
        std::vector<ImageInstance> images_;
        std::vector<ClipShape> shapes_;
        std::vector<LayerEffect> effects_;
        std::vector<GradientUniforms> gradients_;
        std::vector<LayerRect> layers_;
        std::vector<ClipRect> clipStack_;
        std::vector<DrawCmd> openClips_;
        Affine2D transform_;
        bool uniformGradients_ = true;
        LayerSpace space_;
        FrameSizes last_;
    };
}

#endif
