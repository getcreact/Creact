#ifndef CREACT_RENDER_BACKEND_GL_INSTANCE_STREAMS_H
#define CREACT_RENDER_BACKEND_GL_INSTANCE_STREAMS_H

#include "render/backend/draw/draw_list.h"
#include "render/backend/gl/gl_api.h"
#include "render/backend/gl/programs.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace creact {
    struct GLViewport {
        float w = 0.0f;
        float h = 0.0f;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct GlyphTextures {
        GLuint alpha = 0;
        GLuint color = 0;
    };

    class GLInstanceStreams {
    public:
        static constexpr int kRingSize = 4;

        bool create();

        void release();

        void upload(const DrawList &list, const std::vector<TextInstance> &texts);

        void bind() const;

        void setClip(const ClipUniforms *clip) { clip_ = clip; }

        void drawBoxes(const GLProgram &program, size_t first, size_t count, GLViewport viewport,
                       const GradientUniforms *gradient = nullptr);

        void drawTexts(const GLProgram &program, GlyphTextures atlas, size_t first, size_t count, GLViewport viewport);

        void drawImages(const GLProgram &program, GLuint texture, size_t first, size_t count, GLViewport viewport);

    private:
        struct Ring {
            GLuint buffers[kRingSize] = {};

            GLuint at(int index) const { return buffers[index]; }
        };

        void setInstanceAttributes(uint32_t count, GLsizei stride, size_t base);

        void draw(size_t count);

        void useProgram(const GLProgram &program, GLViewport viewport) const;

        GLuint vao_ = 0;
        GLuint quadVertices_ = 0;
        GLuint quadIndices_ = 0;
        Ring boxes_;
        Ring texts_;
        Ring images_;
        int current_ = 0;
        uint32_t enabledAttributes_ = 0;
        const ClipUniforms *clip_ = nullptr;
    };
}

#endif
