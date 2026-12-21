#include "buffered_log.h"
#include "diagnostics/log.h"
#include "render/backend/renderer.h"

#include <doctest/doctest.h>
#include <glad/glad.h>

#include <memory>
#include <string>

namespace creact::test {
    namespace {
        int gShaderCreateCalls = 0;

        GLuint APIENTRY stubCreateShader(GLenum) {
            ++gShaderCreateCalls;

            return 0;
        }

        void APIENTRY stubShaderSource(GLuint, GLsizei, const GLchar *const *, const GLint *) {
        }

        void APIENTRY stubCompileShader(GLuint) {
        }

        void APIENTRY stubGetShaderiv(GLuint, GLenum, GLint *params) {
            if (params) *params = 0;
        }

        void APIENTRY stubGetShaderInfoLog(GLuint, GLsizei bufSize, GLsizei *length, GLchar *infoLog) {
            if (length) *length = 0;

            if (infoLog && bufSize > 0) infoLog[0] = '\0';
        }

        void APIENTRY stubDeleteShader(GLuint) {
        }

        void discardLog(diag::LogLevel, const char *) {
        }

        struct FailingShaderGL {
            PFNGLCREATESHADERPROC createShader = glad_glCreateShader;
            PFNGLSHADERSOURCEPROC shaderSource = glad_glShaderSource;
            PFNGLCOMPILESHADERPROC compileShader = glad_glCompileShader;
            PFNGLGETSHADERIVPROC getShaderiv = glad_glGetShaderiv;
            PFNGLGETSHADERINFOLOGPROC getShaderInfoLog = glad_glGetShaderInfoLog;
            PFNGLDELETESHADERPROC deleteShader = glad_glDeleteShader;

            FailingShaderGL() {
                glad_glCreateShader = &stubCreateShader;
                glad_glShaderSource = &stubShaderSource;
                glad_glCompileShader = &stubCompileShader;
                glad_glGetShaderiv = &stubGetShaderiv;
                glad_glGetShaderInfoLog = &stubGetShaderInfoLog;
                glad_glDeleteShader = &stubDeleteShader;
                gShaderCreateCalls = 0;
                diag::setLogSink(&discardLog);
            }

            ~FailingShaderGL() {
                installBufferedLogSink();
                glad_glCreateShader = createShader;
                glad_glShaderSource = shaderSource;
                glad_glCompileShader = compileShader;
                glad_glGetShaderiv = getShaderiv;
                glad_glGetShaderInfoLog = getShaderInfoLog;
                glad_glDeleteShader = deleteShader;
            }
        };

        std::unique_ptr<IRendererBackend> backendWithoutWindow() {
            std::unique_ptr<IRendererBackend> backend = createRendererGL(RendererOptions{});
            REQUIRE(backend != nullptr);
            backend->resize(320, 240, 1.0f);

            return backend;
        }

        FrameTarget frameTarget() {
            FrameTarget target;
            target.width = 320;
            target.height = 240;

            return target;
        }
    }

    TEST_CASE("GL renderer lifecycle: shutdown clears the GPU state so the next frame sets it up again") {
        FailingShaderGL gl;
        const std::unique_ptr<IRendererBackend> backend = backendWithoutWindow();
        const FrameTarget target = frameTarget();

        CHECK_FALSE(backend->submit(nullptr, target));
        const int afterFirst = gShaderCreateCalls;
        REQUIRE(afterFirst > 0);

        CHECK_FALSE(backend->submit(nullptr, target));
        CHECK(gShaderCreateCalls == afterFirst);

        backend->shutdown();

        CHECK_FALSE(backend->submit(nullptr, target));
        CHECK(gShaderCreateCalls > afterFirst);
    }

    TEST_CASE("GL renderer lifecycle: losing the surface clears the same GPU state shutdown does") {
        FailingShaderGL gl;
        const std::unique_ptr<IRendererBackend> backend = backendWithoutWindow();

        CHECK_FALSE(backend->submit(nullptr, frameTarget()));
        const int afterFirst = gShaderCreateCalls;
        REQUIRE(afterFirst > 0);

        backend->surfaceLost();
        std::string error;
        CHECK_FALSE(backend->surfaceRestored(nullptr, &error));
        CHECK(gShaderCreateCalls > afterFirst);
    }
}
