#ifndef CREACT_RENDER_BACKEND_GL_PROGRAMS_H
#define CREACT_RENDER_BACKEND_GL_PROGRAMS_H

#include "render/backend/draw/draw_types.h"
#include "render/backend/gl/gl_api.h"
#include "render/backend/gl/shader_sources.h"

namespace creact {
    struct GLProgram {
        GLuint id = 0;
        GLint viewport = -1;
        GLint origin = -1;
        GLint texture = -1;
        GLint colorTexture = -1;
        GLint clipInfo = -1;
        GLint clipMatrix = -1;
        GLint clipOffset = -1;
        GLint clipRadii = -1;
        GLint gradInfo = -1;
        GLint gradColors = -1;
        GLint gradOffsets = -1;

        void use(float viewportW, float viewportH, float originX, float originY) const;

        void setClip(const ClipUniforms &clip) const;

        void setGradient(const GradientUniforms &gradient) const;
    };

    GLuint linkGlProgram(const glsl::ProgramSource &source);

    struct GLPrograms {
        GLProgram box;
        GLProgram text;
        GLProgram image;

        bool build();

        void release();
    };
}

#endif
