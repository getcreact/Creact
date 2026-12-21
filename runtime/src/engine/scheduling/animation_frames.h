#ifndef CREACT_ENGINE_SCHEDULING_ANIMATION_FRAMES_H
#define CREACT_ENGINE_SCHEDULING_ANIMATION_FRAMES_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>
#include <vector>

namespace creact {
    struct AnimationFrame {
        uint64_t id;
        JSValue fn;
    };

    struct AnimationFrameQueue {
        std::vector<AnimationFrame> frames;
        std::vector<AnimationFrame> running;
        uint64_t nextId = 1;
    };

    void installAnimationFrameGlobals(JSContext *ctx, JSValueConst global);

    void runAnimationFrames(JSRuntime::Impl &impl);

    void releaseAnimationFrames(JSContext *ctx, AnimationFrameQueue &queue);
}

#endif
