#ifndef CREACT_ENGINE_RUNTIME_IMPL_H
#define CREACT_ENGINE_RUNTIME_IMPL_H

#include "engine/bindings/bridge_bindings.h"
#include "engine/bindings/command_ring_bindings.h"
#include "engine/bindings/input_bindings.h"
#include "engine/bindings/web_state.h"
#include "engine/js_exceptions.h"
#include "engine/js_runtime.h"
#include "engine/scheduling/animation_frames.h"
#include "engine/scheduling/bridge_pump.h"
#include "engine/scheduling/promise_rejections.h"
#include "engine/scheduling/timers.h"

#include <quickjs.h>

#include <chrono>
#include <memory>
#include <utility>

namespace creact {
    struct JSRuntime::Impl {
        Options opts;
        bool initialized = false;

        ::JSRuntime *rt = nullptr;
        JSContext *ctx = nullptr;
        JSValue global = JS_UNDEFINED;
        JSValue engineNs = JS_UNDEFINED;
        JSValue nativeNs = JS_UNDEFINED;
        JSValue inputNs = JS_UNDEFINED;

        BridgeEvents bridge;
        PendingQueries queries;
        InputSubscribers input;
        TimerQueue timers;
        AnimationFrameQueue animationFrames;
        UnhandledRejections rejections;
        CommandRingState ring;
        js::ThrowIncident throwIncident;
        std::unique_ptr<WebState> web;
        JSValue layoutListener = JS_UNDEFINED;
        bool layoutNotifyRequested = false;

        std::chrono::steady_clock::time_point startedAt = std::chrono::steady_clock::now();

        explicit Impl(Options o) : opts(std::move(o)) {}

        double now() const {
            using namespace std::chrono;

            if (opts.clockMs) return opts.clockMs();

            return duration<double, std::milli>(steady_clock::now() - startedAt).count();
        }

        void enterFromHost() const;
    };

    JSRuntime::Impl *runtimeImpl(JSContext *ctx);
}

#endif
