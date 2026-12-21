#include "render/backend/gl/shader_sources.h"

#include "render/backend/gl/embedded_shaders.h"
#include "render/backend/gl/gl_api.h"
#include "render/backend/gl/glsl_adapter.h"

namespace creact::glsl {
    namespace {
        std::string_view versionPrefix() {
#if CREACT_GL_ES
            return "#version 320 es\nprecision highp float;\nprecision highp sampler2D;\n";
#else
            return "#version 330 core\n";
#endif
        }

        std::string_view embeddedSource(std::string_view name) {
            for (const ShaderFile &file: embeddedShaderFiles()) {
                if (file.name == name) return file.source;
            }

            return {};
        }

        ProgramSource program(std::string_view stem) {
            const std::string vertex = std::string(stem) + ".vert";
            const std::string fragment = std::string(stem) + ".frag";

            return ProgramSource{
                adaptForGl(embeddedSource(vertex), Stage::Vertex, versionPrefix()),
                adaptForGl(embeddedSource(fragment), Stage::Fragment, versionPrefix())
            };
        }
    }

    ProgramSource boxProgram() {
        return program("box");
    }

    ProgramSource textProgram() {
        return program("text");
    }

    ProgramSource imageProgram() {
        return program("image");
    }

    ProgramSource effectProgram() {
        return program("effect");
    }
}
