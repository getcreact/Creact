#ifndef CREACT_RENDER_BACKEND_GL_LAYER_TARGETS_H
#define CREACT_RENDER_BACKEND_GL_LAYER_TARGETS_H

#include "render/backend/gl/gl_api.h"
#include "render/backend/layer_pool.h"

#include <cstddef>

namespace creact {
    class GLLayerTargets {
    public:
        struct Target {
            GLuint framebuffer = 0;
            GLuint texture = 0;

            explicit operator bool() const { return framebuffer != 0; }

            bool operator==(const Target &other) const = default;
        };

        Target acquire(int width, int height);

        Target cleared(int width, int height);

        void giveBack(const Target &target);

        void endFrame();

        void release();

        void forget();

        size_t size() const { return pool_.size(); }

    private:
        LayerPool<Target> pool_;
    };
}

#endif
