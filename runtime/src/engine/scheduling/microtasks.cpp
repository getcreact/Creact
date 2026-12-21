#include "engine/scheduling/microtasks.h"

#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/runtime_impl.h"

namespace creact {
    namespace {
        constexpr int kMicrotaskBudget = 100000;

        JSValue jsMicrotaskJob(JSContext *ctx, int, JSValueConst *argv) {
            return JS_Call(ctx, argv[0], JS_UNDEFINED, 0, nullptr);
        }

        JSValue jsQueueMicrotask(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (argc < 1 || !JS_IsFunction(ctx, argv[0])) return JS_UNDEFINED;

            return JS_EnqueueJob(ctx, jsMicrotaskJob, 1, &argv[0]) < 0 ? JS_EXCEPTION : JS_UNDEFINED;
        }
    }

    void installMicrotaskGlobals(JSContext *ctx, JSValueConst global) {
        bindings::defineFunction<jsQueueMicrotask>(ctx, global, "queueMicrotask", 1);
    }

    void drainMicrotasks(JSRuntime::Impl &impl) {
        for (int budget = kMicrotaskBudget; budget > 0; --budget) {
            JSContext *jobCtx = nullptr;
            const int r = JS_ExecutePendingJob(impl.rt, &jobCtx);
            if (r == 0) return;

            if (r < 0) js::reportException(jobCtx ? jobCtx : impl.ctx, "pending job");
            else js::noteCallSucceeded(jobCtx ? jobCtx : impl.ctx);
        }

        CREACT_LOG_WARN("pending job budget exhausted, possible runaway microtask loop in JS");
    }
}
