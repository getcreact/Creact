#include "render/backend/gl/blend_state.h"

#include "render/backend/gl/gl_api.h"

namespace creact {
    namespace {
        GLenum glFactor(BlendFactor factor) {
            switch (factor) {
                case BlendFactor::One: return GL_ONE;
                case BlendFactor::OneMinusSrcColor: return GL_ONE_MINUS_SRC_COLOR;
                case BlendFactor::DstColor: return GL_DST_COLOR;
                case BlendFactor::OneMinusSrcAlpha: break;
            }

            return GL_ONE_MINUS_SRC_ALPHA;
        }
    }

    void setGlBlendMode(BlendMode mode) {
        const BlendEquation eq = blendEquation(mode);
        glBlendFuncSeparate(glFactor(eq.srcColor), glFactor(eq.dstColor), glFactor(eq.srcAlpha), glFactor(eq.dstAlpha));
    }

    void enableGlBlend(BlendMode mode) {
        glEnable(GL_BLEND);
        setGlBlendMode(mode);
    }
}
