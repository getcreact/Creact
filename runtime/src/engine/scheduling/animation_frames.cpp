#include "engine/scheduling/animation_frames.h"

#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"
#include "engine/scheduling/microtasks.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        JSValue jsRequestAnimationFrame(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1 || !JS_IsFunction(ctx, argv[0])) return JS_NewInt32(ctx, 0);

            AnimationFrameQueue &queue = impl->animationFrames;
            const uint64_t id = queue.nextId++;
            queue.frames.push_back({id, JS_DupValue(ctx, argv[0])});

            return JS_NewInt64(ctx, int64_t(id));
        }

        void cancelQueued(JSContext *ctx, std::vector<AnimationFrame> &frames, uint64_t id) {
            const auto it = std::find_if(frames.begin(), frames.end(),
                                         [&](const AnimationFrame &f) { return f.id == id; });
            if (it == frames.end()) return;

            JS_FreeValue(ctx, it->fn);
            frames.erase(it);
        }

        void cancelRunning(JSContext *ctx, std::vector<AnimationFrame> &running, uint64_t id) {
            for (AnimationFrame &f: running) {
                if (f.id == id) JS_FreeValue(ctx, std::exchange(f.fn, JS_UNDEFINED));
            }
        }

        JSValue jsCancelAnimationFrame(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            const auto id = uint64_t(js::toI64(ctx, argv[0]));
            cancelQueued(ctx, impl->animationFrames.frames, id);
            cancelRunning(ctx, impl->animationFrames.running, id);

            return JS_UNDEFINED;
        }

        void runFrame(JSContext *ctx, AnimationFrame &frame, JSValueConst timestamp) {
            JSValue fn = std::exchange(frame.fn, JS_UNDEFINED);
            if (JS_IsUndefined(fn)) return;

            JSValueConst args[1] = {timestamp};
            JS_FreeValue(ctx, js::callReportingErrors(ctx, fn, 1, args, "requestAnimationFrame callback"));
            JS_FreeValue(ctx, fn);
        }

        void freeFrames(JSContext *ctx, std::vector<AnimationFrame> &frames) {
            for (AnimationFrame &f: frames) JS_FreeValue(ctx, f.fn);
            frames.clear();
        }
    }

    void installAnimationFrameGlobals(JSContext *ctx, JSValueConst global) {
        bindings::defineFunction<jsRequestAnimationFrame>(ctx, global, "requestAnimationFrame", 1);
        bindings::defineFunction<jsCancelAnimationFrame>(ctx, global, "cancelAnimationFrame", 1);
    }

    void runAnimationFrames(JSRuntime::Impl &impl) {
        AnimationFrameQueue &queue = impl.animationFrames;
        if (queue.frames.empty()) return;

        JSContext *ctx = impl.ctx;
        queue.running.swap(queue.frames);
        JSValue timestamp = JS_NewFloat64(ctx, impl.now());
        for (AnimationFrame &frame: queue.running) runFrame(ctx, frame, timestamp);
        JS_FreeValue(ctx, timestamp);
        queue.running.clear();
        drainMicrotasks(impl);
    }

    void releaseAnimationFrames(JSContext *ctx, AnimationFrameQueue &queue) {
        freeFrames(ctx, queue.frames);
        freeFrames(ctx, queue.running);
    }
}
