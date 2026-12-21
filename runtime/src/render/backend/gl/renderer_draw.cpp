#include "render/backend/gl/renderer.h"

#include "render/backend/draw/inline_shadow_blur.h"
#include "render/backend/gl/blend_state.h"

#include <algorithm>

namespace creact {
    namespace {
        void applyBlendMode(BlendMode mode, BlendMode &current) {
            if (mode == current) return;

            setGlBlendMode(mode);
            current = mode;
        }

        void beginDrawState(int framebufferW, int framebufferH) {
            glViewport(0, 0, framebufferW, framebufferH);
            glEnable(GL_BLEND);
            glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_DEPTH_TEST);
        }

        void endDrawState() {
            glDisable(GL_SCISSOR_TEST);
            glDisable(GL_BLEND);
            glUseProgram(0);
            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        }
    }

    bool GLRendererBackend::render(Framebuffer framebuffer) {
        std::lock_guard<std::mutex> lock(drawMutex_);
        if (surfaceGone_ || w_ <= 0 || h_ <= 0 || framebuffer.w <= 0 || framebuffer.h <= 0) return false;

        if (!ensureGpu() || !prepared_) return false;

        if (drawList_.commands().empty()) return true;

        textsWithInlineShadowBlur(drawList_, texts_);
        streams_.upload(drawList_, texts_);
        glyphs_.flush();
        beginDrawState(framebuffer.w, framebuffer.h);
        streams_.bind();
        drawCommands(framebuffer);
        effects_.endFrame();
        endDrawState();

        return true;
    }

    void GLRendererBackend::Frame::applyScissor() const {
        const GLSurface &current = layers.current();
        const ScissorRect r = localRegion(intersect(scissors.top(), current.valid), current.space);
        glEnable(GL_SCISSOR_TEST);
        glScissor(r.x, current.space.height - r.y - r.h, std::max(r.w, 0), std::max(r.h, 0));
    }

    void GLRendererBackend::Frame::bindCurrent() const {
        const GLSurface &current = layers.current();
        glBindFramebuffer(GL_FRAMEBUFFER, current.framebuffer);
        glViewport(0, 0, current.space.width, current.space.height);
    }

    GLViewport GLRendererBackend::Frame::viewport() const {
        const EffectTarget &space = layers.current().space;
        const float sx = scale.x > 0.0f ? scale.x : 1.0f;
        const float sy = scale.y > 0.0f ? scale.y : 1.0f;

        return GLViewport{float(space.width) / sx, float(space.height) / sy, float(space.x) / sx, float(space.y) / sy};
    }

    GLEffectPass GLRendererBackend::Frame::effectPass() const {
        return GLEffectPass{effects, scissors.top(), layers.current(), clips.uniforms()};
    }

    void GLRendererBackend::drawCommands(Framebuffer framebuffer) {
        GLint host = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &host);
        const ScissorRect full{0, 0, framebuffer.w, framebuffer.h};
        Frame frame{
            framebuffer,
            preparedScale_,
            ScissorStack(framebuffer.w, framebuffer.h, preparedScale_),
            ClipShapeStack(drawList_.clipShapes()),
            LayerStack<GLSurface>(GLSurface{GLuint(host), 0, EffectTarget{0, 0, framebuffer.w, framebuffer.h}, full}),
            EffectFrame{framebuffer.w, framebuffer.h, preparedScale_.x, preparedScale_.y, true}
        };
        streams_.setClip(&frame.clips.uniforms());
        frame.applyScissor();
        for (const DrawCmd &cmd: drawList_.commands()) drawCommand(frame, cmd);

        glBindFramebuffer(GL_FRAMEBUFFER, GLuint(host));
        glViewport(0, 0, framebuffer.w, framebuffer.h);
        streams_.setClip(nullptr);
        layers_.endFrame();
    }

    void GLRendererBackend::drawCommand(Frame &frame, const DrawCmd &cmd) {
        switch (cmd.kind) {
            case DrawKind::Box:
                streams_.drawBoxes(programs_.box, cmd.instanceFirst, cmd.instanceCount, frame.viewport(),
                                   entryAt(drawList_.gradients(), cmd.gradient));
                break;
            case DrawKind::Text:
            case DrawKind::TextShadow:
                streams_.drawTexts(programs_.text, GlyphTextures{glyphs_.alphaTexture(), glyphs_.colorTexture()},
                                   cmd.instanceFirst, cmd.instanceCount, frame.viewport());
                break;
            case DrawKind::Image:
            case DrawKind::ImageShadow:
                applyBlendMode(cmd.blend, frame.blend);
                streams_.drawImages(programs_.image, resolveTexture(cmd.texture), cmd.instanceFirst, cmd.instanceCount,
                                    frame.viewport());
                applyBlendMode(BlendMode::Normal, frame.blend);
                break;
            case DrawKind::BeginClip:
                frame.scissors.push(cmd.clip);
                frame.clips.push(cmd.shape);
                frame.applyScissor();
                break;
            case DrawKind::EndClip:
                frame.scissors.pop();
                frame.clips.pop();
                frame.applyScissor();
                break;
            case DrawKind::BeginLayer: beginLayer(frame, cmd); break;
            case DrawKind::EndLayer: endLayer(frame, cmd); break;
            case DrawKind::Backdrop: drawBackdrop(frame, cmd); break;
        }
    }

    GLSurface GLRendererBackend::layerSurface(const DrawCmd &cmd) {
        const LayerRect *rect = entryAt(drawList_.layerRects(), cmd.layer);
        if (!rect || rect->empty()) return GLSurface{};

        const GLLayerTargets::Target target = layers_.cleared(rect->targetW, rect->targetH);
        if (!target) return GLSurface{};

        return GLSurface{
            target.framebuffer, target.texture, EffectTarget{rect->x, rect->y, rect->targetW, rect->targetH},
            ScissorRect{rect->x, rect->y, rect->w, rect->h}
        };
    }

    void GLRendererBackend::beginLayer(Frame &frame, const DrawCmd &cmd) {
        const GLSurface layer = layerSurface(cmd);
        frame.layers.push(layer, cmd.clip);
        if (!layer) return;

        frame.scissors.pushBound(effectRegion(cmd.clip, frame.effects));
        frame.bindCurrent();
        frame.applyScissor();
    }

    void GLRendererBackend::endLayer(Frame &frame, const DrawCmd &cmd) {
        const auto closed = frame.layers.pop();
        if (!closed || !closed->target) return;

        const GLSurface &layer = closed->target;
        frame.scissors.popBound();
        frame.bindCurrent();
        frame.applyScissor();
        if (const LayerEffect *effect = entryAt(drawList_.effects(), cmd.effect)) {
            effects_.compositeLayer(frame.effectPass(), layer, closed->bounds, *effect);
            layers_.giveBack(layer.target());
            resumeAfterEffect(frame);

            return;
        }

        streams_.setClip(&ClipShapeStack::none());
        applyBlendMode(BlendMode::Normal, frame.blend);
        streams_.drawImages(programs_.image, layer.texture, cmd.instanceFirst, 1, frame.viewport());
        streams_.setClip(&frame.clips.uniforms());
        layers_.giveBack(layer.target());
    }

    void GLRendererBackend::drawBackdrop(Frame &frame, const DrawCmd &cmd) {
        const LayerEffect *effect = entryAt(drawList_.effects(), cmd.effect);
        if (!effect) return;

        effects_.backdrop(frame.effectPass(), frame.layers.below(effect->fromParent ? 1 : 0), cmd.clip, *effect);
        resumeAfterEffect(frame);
    }

    void GLRendererBackend::resumeAfterEffect(Frame &frame) {
        frame.blend = BlendMode::Normal;
        frame.bindCurrent();
        frame.applyScissor();
        streams_.bind();
    }
}
