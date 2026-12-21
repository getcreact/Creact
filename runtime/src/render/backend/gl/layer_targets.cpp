#include "render/backend/gl/layer_targets.h"

#include "diagnostics/log.h"

namespace creact {
    namespace {
        GLuint createColorTexture(int width, int height) {
            GLuint texture = 0;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

            return texture;
        }

        GLLayerTargets::Target createTarget(int width, int height) {
            GLint previousFramebuffer = 0;
            GLint previousTexture = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
            GLLayerTargets::Target t;
            t.texture = createColorTexture(width, height);
            glGenFramebuffers(1, &t.framebuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, t.framebuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.texture, 0);
            const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
            glBindFramebuffer(GL_FRAMEBUFFER, GLuint(previousFramebuffer));
            glBindTexture(GL_TEXTURE_2D, GLuint(previousTexture));
            if (complete) return t;

            CREACT_LOG_ERROR("creact GL: offscreen layer framebuffer %dx%d is incomplete", width, height);
            glDeleteFramebuffers(1, &t.framebuffer);
            glDeleteTextures(1, &t.texture);

            return {};
        }

        void destroyTarget(const GLLayerTargets::Target &t, int, int) {
            if (t.framebuffer) glDeleteFramebuffers(1, &t.framebuffer);

            if (t.texture) glDeleteTextures(1, &t.texture);
        }
    }

    GLLayerTargets::Target GLLayerTargets::acquire(int width, int height) {
        return pool_.acquire(width, height, createTarget);
    }

    GLLayerTargets::Target GLLayerTargets::cleared(int width, int height) {
        const Target target = acquire(width, height);
        if (!target) return target;

        GLfloat clearColor[4] = {};
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
        glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);

        return target;
    }

    void GLLayerTargets::giveBack(const Target &target) {
        if (target) pool_.release(target);
    }

    void GLLayerTargets::endFrame() {
        pool_.endFrame(destroyTarget);
    }

    void GLLayerTargets::release() {
        pool_.clear(destroyTarget);
    }

    void GLLayerTargets::forget() {
        pool_.forget();
    }
}
