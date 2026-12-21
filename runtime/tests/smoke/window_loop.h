#ifndef CREACT_SMOKE_WINDOW_LOOP_H
#define CREACT_SMOKE_WINDOW_LOOP_H

#include "backend_types.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

namespace creact::smoke {
    class WindowLoop {
    public:
        WindowLoop(Host &host, BackendContext &ctx, const SmokeBackend &backend, float scale, bool alwaysRedraw)
            : host_(host), ctx_(ctx), backend_(backend), scale_(scale), alwaysRedraw_(alwaysRedraw) {}

        void run();

        void logStats() const;

    private:
        bool rescaleForKey(const SDL_Event &ev);

        void handle(const SDL_Event &ev);

        void pumpEvents();

        void presentIfOwed(float dt);

        Host &host_;
        BackendContext &ctx_;
        const SmokeBackend &backend_;
        float scale_;
        bool alwaysRedraw_;
        bool running_ = true;
        bool needsPresent_ = true;
        unsigned long long loopIterations_ = 0;
        unsigned long long presentedFrames_ = 0;
    };
}

#endif
