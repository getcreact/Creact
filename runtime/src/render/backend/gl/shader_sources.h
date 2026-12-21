#ifndef CREACT_RENDER_BACKEND_GL_SHADER_SOURCES_H
#define CREACT_RENDER_BACKEND_GL_SHADER_SOURCES_H

#include <string>

namespace creact::glsl {
    struct ProgramSource {
        std::string vertex;
        std::string fragment;
    };

    ProgramSource boxProgram();

    ProgramSource textProgram();

    ProgramSource imageProgram();

    ProgramSource effectProgram();
}

#endif
