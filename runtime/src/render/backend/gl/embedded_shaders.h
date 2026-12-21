#ifndef CREACT_RENDER_BACKEND_GL_EMBEDDED_SHADERS_H
#define CREACT_RENDER_BACKEND_GL_EMBEDDED_SHADERS_H

#include <span>
#include <string_view>

namespace creact::glsl {
    struct ShaderFile {
        std::string_view name;
        std::string_view source;
    };

    std::span<const ShaderFile> embeddedShaderFiles();
}

#endif
