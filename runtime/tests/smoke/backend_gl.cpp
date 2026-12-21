#include "backend_gl.h"

#include "log.h"
#include "sdl_error.h"

#if defined(CREACT_BACKEND_OPENGL)

#if defined(__has_include)
#if __has_include(<glad/glad.h>)
#include <glad/glad.h>
#define CREACT_SMOKE_GLAD 1
#elif __has_include(<GLES3/gl32.h>)
#include <GLES3/gl32.h>
#define CREACT_SMOKE_GLAD 0
#else
#include <GL/gl.h>
#define CREACT_SMOKE_GLAD 0
#endif
#else
#include <glad/glad.h>
#define CREACT_SMOKE_GLAD 1
#endif

namespace creact::smoke {
#if CREACT_SMOKE_GLAD
    namespace {
        void *glProcAddress(const char *name) {
            return reinterpret_cast<void *>(SDL_GL_GetProcAddress(name));
        }
    }
#endif

    bool glAvailable(const SmokeBackend &, std::string *why) {
        if (SDL_GL_LoadLibrary(nullptr)) return true;

        if (why) *why = sdlErrorOr("no OpenGL library");

        return false;
    }

    bool glCreateWindow(const SmokeBackend &, BackendContext &ctx, const char *title, int w, int h) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

        ctx.window = SDL_CreateWindow(title, w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
        if (!ctx.window) {
            ctx.error = std::string("SDL_CreateWindow(OPENGL) failed: ") + SDL_GetError();

            return false;
        }

        ctx.width = w;
        ctx.height = h;

        return true;
    }

    bool glAttach(const SmokeBackend &, BackendContext &ctx) {
        ctx.glContext = SDL_GL_CreateContext(ctx.window);
        if (!ctx.glContext) {
            ctx.error = std::string("SDL_GL_CreateContext failed: ") + SDL_GetError();

            return false;
        }

        if (!SDL_GL_MakeCurrent(ctx.window, ctx.glContext)) {
            ctx.error = std::string("SDL_GL_MakeCurrent failed: ") + SDL_GetError();

            return false;
        }
#if CREACT_SMOKE_GLAD
        if (!gladLoadGLLoader(glProcAddress)) {
            const char *missing = gladMissingGLFunction();
            ctx.error = std::string("gladLoadGLLoader failed, missing ") + (missing ? missing : "unknown entry point");

            return false;
        }
#endif
        SDL_GL_SetSwapInterval(1);
        const GLubyte *version = glGetString(GL_VERSION);
        const GLubyte *renderer = glGetString(GL_RENDERER);
        logf("[smoke] GL %s on %s\n", version ? reinterpret_cast<const char *>(version) : "?",
             renderer ? reinterpret_cast<const char *>(renderer) : "?");

        return true;
    }

    bool glBeginFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &frame) {
        int fbW = ctx.width, fbH = ctx.height;
        SDL_GetWindowSizeInPixels(ctx.window, &fbW, &fbH);
        frame.width = fbW;
        frame.height = fbH;
        glViewport(0, 0, fbW, fbH);
        glClearColor(kClearColor.r, kClearColor.g, kClearColor.b, kClearColor.a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        return true;
    }

    void glEndFrame(const SmokeBackend &, BackendContext &ctx, FrameContext &) {
        SDL_GL_SwapWindow(ctx.window);
    }

    void glDestroy(const SmokeBackend &, BackendContext &ctx) {
        if (ctx.glContext) {
            SDL_GL_DestroyContext(ctx.glContext);
            ctx.glContext = nullptr;
        }
    }
}

#endif
