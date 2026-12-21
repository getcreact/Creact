#ifndef CREACT_RENDER_BACKEND_GL_GLSL_ADAPTER_H
#define CREACT_RENDER_BACKEND_GL_GLSL_ADAPTER_H

#include <string>
#include <string_view>

namespace creact::glsl {
    enum class Stage {
        Vertex,
        Fragment,
    };

    std::string adaptForGl(std::string_view vulkanSource, Stage stage, std::string_view versionPrefix);
}

#endif
