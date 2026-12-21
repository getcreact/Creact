#include "render/backend/gl/programs.h"

#include "diagnostics/log.h"

namespace creact {
    namespace {
        constexpr GLsizei kLogBytes = 2048;

        GLuint compileShader(GLenum type, const std::string &source) {
            const GLuint shader = glCreateShader(type);
            const char *text = source.c_str();
            glShaderSource(shader, 1, &text, nullptr);
            glCompileShader(shader);
            GLint ok = 0;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
            if (ok) return shader;

            char log[kLogBytes];
            GLsizei length = 0;
            glGetShaderInfoLog(shader, kLogBytes, &length, log);
            CREACT_LOG_ERROR("creact GL shader compile failed: %s", log);
            glDeleteShader(shader);

            return 0;
        }

        GLProgram makeProgram(const glsl::ProgramSource &source, const char *sampler) {
            GLProgram program;
            program.id = linkGlProgram(source);
            if (!program.id) return program;

            program.viewport = glGetUniformLocation(program.id, "uViewport");
            program.origin = glGetUniformLocation(program.id, "uOrigin");
            if (sampler) program.texture = glGetUniformLocation(program.id, sampler);

            program.clipInfo = glGetUniformLocation(program.id, "uClipInfo");
            program.clipMatrix = glGetUniformLocation(program.id, "uClipMatrix");
            program.clipOffset = glGetUniformLocation(program.id, "uClipOffset");
            program.clipRadii = glGetUniformLocation(program.id, "uClipRadii");
            program.gradInfo = glGetUniformLocation(program.id, "uGradInfo");
            program.gradColors = glGetUniformLocation(program.id, "uGradColors");
            program.gradOffsets = glGetUniformLocation(program.id, "uGradOffsets");

            return program;
        }
    }

    GLuint linkGlProgram(const glsl::ProgramSource &source) {
        const GLuint vertex = compileShader(GL_VERTEX_SHADER, source.vertex);
        const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, source.fragment);
        if (!vertex || !fragment) {
            if (vertex) glDeleteShader(vertex);

            if (fragment) glDeleteShader(fragment);

            return 0;
        }

        const GLuint program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (ok) return program;

        char log[kLogBytes];
        GLsizei length = 0;
        glGetProgramInfoLog(program, kLogBytes, &length, log);
        CREACT_LOG_ERROR("creact GL program link failed: %s", log);
        glDeleteProgram(program);

        return 0;
    }

    void GLProgram::use(float viewportW, float viewportH, float originX, float originY) const {
        glUseProgram(id);
        glUniform2f(viewport, viewportW, viewportH);
        glUniform2f(origin, originX, originY);
        if (texture >= 0) glUniform1i(texture, 0);

        if (colorTexture >= 0) glUniform1i(colorTexture, 1);
    }

    void GLProgram::setClip(const ClipUniforms &clip) const {
        glUniform4fv(clipInfo, 1, clip.info);
        glUniform4fv(clipMatrix, kMaxShapedClips, &clip.matrix[0][0]);
        glUniform4fv(clipOffset, kMaxShapedClips, &clip.offset[0][0]);
        glUniform4fv(clipRadii, kMaxShapedClips, &clip.radii[0][0]);
    }

    void GLProgram::setGradient(const GradientUniforms &gradient) const {
        glUniform4fv(gradInfo, 1, gradient.info);
        glUniform4fv(gradColors, GLsizei(kMaxGradientStops), &gradient.colors[0][0]);
        glUniform4fv(gradOffsets, GLsizei(kMaxGradientStops / 4), &gradient.offsets[0][0]);
    }

    bool GLPrograms::build() {
        box = makeProgram(glsl::boxProgram(), nullptr);
        text = makeProgram(glsl::textProgram(), "uAtlas");
        if (text.id) text.colorTexture = glGetUniformLocation(text.id, "uColorAtlas");
        image = makeProgram(glsl::imageProgram(), "uImage");

        return box.id && text.id && image.id;
    }

    void GLPrograms::release() {
        for (GLProgram *program: {&box, &text, &image}) {
            if (program->id) glDeleteProgram(program->id);

            *program = GLProgram{};
        }
    }
}
