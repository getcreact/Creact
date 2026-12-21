#include "window_loop.h"

#include "backends.h"
#include "log.h"
#include "scale.h"
#include "window_scaling.h"

#include <creact/creact_sdl.h>

namespace creact::smoke {
    namespace {
        constexpr int kIdleWaitMs = 100;

        float scaleForKey(SDL_Keycode key, float scale) {
            switch (key) {
                case SDLK_EQUALS:
                case SDLK_PLUS:
                case SDLK_KP_PLUS: return stepScale(scale, +1);
                case SDLK_MINUS:
                case SDLK_KP_MINUS: return stepScale(scale, -1);
                case SDLK_0:
                case SDLK_KP_0: return 1.0f;
                default: return scale;
            }
        }

        bool isViewportChange(const SDL_Event &ev) {
            return ev.type == SDL_EVENT_WINDOW_RESIZED || ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
                   ev.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED;
        }

        bool isQuit(const SDL_Event &ev) {
            return ev.type == SDL_EVENT_QUIT || (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE);
        }
    }

    void WindowLoop::run() {
        Uint64 last = SDL_GetPerformanceCounter();
        const double freq = double(SDL_GetPerformanceFrequency());
        while (running_) {
            pumpEvents();
            if (!running_) break;

            const Uint64 now = SDL_GetPerformanceCounter();
            const float dt = float((now - last) / freq);
            last = now;
            presentIfOwed(dt);
            ++loopIterations_;
        }
    }

    void WindowLoop::logStats() const {
        logf("[smoke] loop stats: %llu iterations, %llu frames presented (%s)\n", loopIterations_, presentedFrames_,
             alwaysRedraw_ ? "always-redraw" : "demand-driven");
    }

    bool WindowLoop::rescaleForKey(const SDL_Event &ev) {
        if (ev.type != SDL_EVENT_KEY_DOWN || (ev.key.mod & SDL_KMOD_CTRL) == 0) return false;

        const float next = scaleForKey(ev.key.key, scale_);
        if (next == scale_) return false;

        scale_ = applyScale(host_, ctx_, backend_, next, "key");

        return true;
    }

    void WindowLoop::handle(const SDL_Event &ev) {
        if (isQuit(ev)) {
            running_ = false;

            return;
        }

        if (rescaleForKey(ev)) return;

        if (isViewportChange(ev)) {
            if (backend_.kind == BackendKind::GL) snapWindowToAspect(ctx_);

            scale_ = applyViewport(host_, ctx_, backend_, "fit");
        }

        creact_event ce{};
        if (creact_event_from_sdl(&ev, windowPixelDensity(ctx_.window), &ce)) host_.handleEvent(ce);
    }

    void WindowLoop::pumpEvents() {
        SDL_Event ev;
        if (needsPresent_ || alwaysRedraw_) {
            while (SDL_PollEvent(&ev)) {
                handle(ev);
                if (!running_) break;
            }
        } else if (SDL_WaitEventTimeout(&ev, kIdleWaitMs)) {
            handle(ev);
            while (running_ && SDL_PollEvent(&ev)) handle(ev);
        }
    }

    void WindowLoop::presentIfOwed(float dt) {
        host_.tick(dt);
        needsPresent_ = host_.needsRedraw();
        if (!needsPresent_ && !alwaysRedraw_) return;

        renderFrame(backend_, ctx_, host_);
        ++presentedFrames_;
    }
}
