#include "render/backend/draw/draw_buffers.h"

namespace creact {
    namespace {
        template<typename T>
        void reserveWithHeadroom(std::vector<T> &vec, size_t lastFrame) {
            if (lastFrame == 0) return;

            const size_t want = lastFrame + lastFrame / 4 + 8;
            if (vec.capacity() < want) vec.reserve(want);
        }

        ImageInstance layerComposite(const ClipRect &bounds, const LayerRect &rect, const LayerSpace &space,
                                     float opacity, bool flipV) {
            const float tw = rect.targetW > 0 ? float(rect.targetW) : 1.0f;
            const float th = rect.targetH > 0 ? float(rect.targetH) : 1.0f;
            const float v0 = (bounds.y * space.scaleY - float(rect.y)) / th;
            const float vh = bounds.h * space.scaleY / th;
            ImageInstance composite{};
            composite.x = bounds.x;
            composite.y = bounds.y;
            composite.w = bounds.w;
            composite.h = bounds.h;
            composite.uvX = (bounds.x * space.scaleX - float(rect.x)) / tw;
            composite.uvW = bounds.w * space.scaleX / tw;
            composite.uvY = flipV ? 1.0f - v0 : v0;
            composite.uvH = flipV ? -vh : vh;
            composite.r = composite.g = composite.b = composite.a = opacity;
            composite.premultiplied = 1.0f;

            return composite;
        }

        bool drawsInstances(DrawKind kind) {
            return kind == DrawKind::Box || kind == DrawKind::Text || kind == DrawKind::TextShadow ||
                   kind == DrawKind::Image || kind == DrawKind::ImageShadow;
        }

        bool continues(const DrawCmd &prev, const DrawCmd &next) {
            return prev.kind == next.kind && drawsInstances(prev.kind) && prev.gradient < 0 && next.gradient < 0 &&
                   prev.texture == next.texture && prev.shadowBlur == next.shadowBlur && prev.blend == next.blend &&
                   prev.shape == next.shape && prev.effect == next.effect &&
                   prev.instanceFirst + prev.instanceCount == next.instanceFirst;
        }
    }

    DrawCmd DrawBuffers::commandFor(DrawKind kind, size_t first, size_t count, void *texture, float shadowBlur) {
        DrawCmd cmd;
        cmd.kind = kind;
        cmd.instanceFirst = first;
        cmd.instanceCount = count;
        cmd.texture = texture;
        cmd.shadowBlur = shadowBlur;

        return cmd;
    }

    void DrawBuffers::clear() {
        cmds_.clear();
        boxes_.clear();
        texts_.clear();
        images_.clear();
        shapes_.clear();
        effects_.clear();
        gradients_.clear();
        layers_.clear();
        clipStack_.clear();
        openClips_.clear();
        transform_ = Affine2D::identity();
    }

    void DrawBuffers::reserveLikeLastFrame() {
        reserveWithHeadroom(cmds_, last_.cmds);
        reserveWithHeadroom(boxes_, last_.boxes);
        reserveWithHeadroom(texts_, last_.texts);
        reserveWithHeadroom(images_, last_.images);
    }

    void DrawBuffers::rememberFrameSizes() {
        last_ = FrameSizes{cmds_.size(), boxes_.size(), texts_.size(), images_.size()};
    }

    void DrawBuffers::addBox(const BoxInstance &box) {
        const size_t index = push(boxes_, box);
        if (!cmds_.empty() && cmds_.back().kind == DrawKind::Box && cmds_.back().gradient < 0) {
            ++cmds_.back().instanceCount;

            return;
        }

        cmds_.push_back(commandFor(DrawKind::Box, index, 1));
    }

    void DrawBuffers::addGradientBox(const BoxInstance &box, const GradientUniforms &gradient) {
        DrawCmd cmd = commandFor(DrawKind::Box, push(boxes_, box), 1);
        cmd.gradient = int(gradients_.size());
        gradients_.push_back(gradient);
        cmds_.push_back(cmd);
    }

    int DrawBuffers::addEffect(const LayerEffect &effect) {
        effects_.push_back(effect);

        return int(effects_.size() - 1);
    }

    void DrawBuffers::addBackdrop(const ClipRect &bounds, int effect) {
        DrawCmd cmd = commandFor(DrawKind::Backdrop);
        cmd.clip = bounds;
        cmd.effect = effect;
        cmds_.push_back(cmd);
    }

    void DrawBuffers::closeTextRun(size_t first, DrawKind kind, float shadowBlur) {
        const size_t count = texts_.size() - first;
        if (count == 0) return;

        const bool shadow = kind == DrawKind::TextShadow;
        if (!cmds_.empty() && cmds_.back().kind == kind && (!shadow || cmds_.back().shadowBlur == shadowBlur)) {
            cmds_.back().instanceCount += count;

            return;
        }

        cmds_.push_back(commandFor(kind, first, count, nullptr, shadowBlur));
    }

    void DrawBuffers::addImage(const ImageInstance &image, DrawKind kind, void *texture, float shadowBlur,
                               BlendMode blend) {
        DrawCmd cmd = commandFor(kind, push(images_, image), 1, texture, shadowBlur);
        cmd.blend = blend;
        if (!cmds_.empty() && continues(cmds_.back(), cmd)) {
            ++cmds_.back().instanceCount;

            return;
        }

        cmds_.push_back(cmd);
    }

    size_t DrawBuffers::beginLayer() {
        cmds_.push_back(commandFor(DrawKind::BeginLayer));

        return cmds_.size() - 1;
    }

    void DrawBuffers::endLayer(size_t beginIndex, const ClipRect &bounds, const LayerRect &rect, float opacity,
                               bool flipV, int effect) {
        const int layer = int(layers_.size());
        layers_.push_back(rect);
        if (beginIndex < cmds_.size()) {
            cmds_[beginIndex].clip = bounds;
            cmds_[beginIndex].layer = layer;
        }

        images_.push_back(layerComposite(bounds, rect, space_, opacity, flipV));
        DrawCmd end = commandFor(DrawKind::EndLayer, images_.size() - 1, 1);
        end.effect = effect;
        end.layer = layer;
        cmds_.push_back(end);
    }

    void DrawBuffers::dropLayer(size_t beginIndex) {
        if (beginIndex >= cmds_.size() || cmds_[beginIndex].kind != DrawKind::BeginLayer) return;

        cmds_.erase(cmds_.begin() + std::ptrdiff_t(beginIndex));
        mergeIntoPrevious(beginIndex);
    }

    void DrawBuffers::mergeIntoPrevious(size_t index) {
        if (index == 0 || index >= cmds_.size() || !continues(cmds_[index - 1], cmds_[index])) return;

        cmds_[index - 1].instanceCount += cmds_[index].instanceCount;
        cmds_.erase(cmds_.begin() + std::ptrdiff_t(index));
    }
}
