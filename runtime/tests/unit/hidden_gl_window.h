#ifndef CREACT_TESTS_UNIT_HIDDEN_GL_WINDOW_H
#define CREACT_TESTS_UNIT_HIDDEN_GL_WINDOW_H

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <array>

namespace creact::test {
    constexpr int kGlWindowSize = 64;

    using ReadPixelsProc = void(APIENTRY *)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);

    inline void *glProcAddress(const char *name) {
        return reinterpret_cast<void *>(SDL_GL_GetProcAddress(name));
    }

    class HiddenGlWindow {
    public:
        HiddenGlWindow() {
            videoReady_ = SDL_InitSubSystem(SDL_INIT_VIDEO);
            if (!videoReady_) return;

            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            window_ = SDL_CreateWindow("creact-gl-test", kGlWindowSize, kGlWindowSize,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
            if (window_) context_ = SDL_GL_CreateContext(window_);

            if (context_ && gladLoadGLLoader(glProcAddress)) {
                readPixels_ = reinterpret_cast<ReadPixelsProc>(SDL_GL_GetProcAddress("glReadPixels"));
            }
        }

        ~HiddenGlWindow() {
            if (context_) SDL_GL_DestroyContext(context_);

            if (window_) SDL_DestroyWindow(window_);

            if (videoReady_) SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }

        HiddenGlWindow(const HiddenGlWindow &) = delete;

        HiddenGlWindow &operator=(const HiddenGlWindow &) = delete;

        bool ready() const { return readPixels_ != nullptr; }

        SDL_Window *window() const { return window_; }

        std::array<int, 3> pixel(int x, int y) const {
            unsigned char rgba[4] = {};
            readPixels_(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

            return {rgba[0], rgba[1], rgba[2]};
        }

    private:
        bool videoReady_ = false;
        SDL_Window *window_ = nullptr;
        SDL_GLContext context_ = nullptr;
        ReadPixelsProc readPixels_ = nullptr;
    };
}

#endif
