#include "engine/scheduling/timers.h"

#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"
#include "engine/scheduling/microtasks.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace creact {
    namespace {
        constexpr double kTimerBudgetMs = 8.0;
        constexpr int kTimerPassLimit = 64;

        double delayArgument(JSContext *ctx, int argc, JSValueConst *argv) {
            const double ms = argc >= 2 ? js::toF64(ctx, argv[1]) : 0.0;

            return std::isfinite(ms) && ms > 0.0 ? ms : 0.0;
        }

        void freeTimer(JSContext *ctx, Timer &t) {
            JS_FreeValue(ctx, t.fn);
            for (JSValue arg: t.args) JS_FreeValue(ctx, arg);
            t.args.clear();
        }

        void reportStringHandlerOnce(TimerQueue &queue) {
            if (queue.stringHandlerReported) return;

            queue.stringHandlerReported = true;
            CREACT_LOG_WARN(
                "setTimeout/setInterval with a non-function handler is ignored (string handlers are not evaluated)");
        }

        JSValue schedule(JSContext *ctx, int argc, JSValueConst *argv, bool repeat) {
            auto *impl = runtimeImpl(ctx);
            if (!impl) return JS_NewInt32(ctx, 0);

            TimerQueue &queue = impl->timers;
            if (argc < 1 || !JS_IsFunction(ctx, argv[0])) {
                if (argc >= 1 && !JS_IsUndefined(argv[0]) && !JS_IsNull(argv[0])) reportStringHandlerOnce(queue);

                return JS_NewInt32(ctx, 0);
            }

            const double delay = delayArgument(ctx, argc, argv);
            const double period = repeat ? std::max(delay, 1.0) : 0.0;
            const uint64_t id = queue.nextId++;
            std::vector<JSValue> args;
            for (int i = 2; i < argc; ++i) args.push_back(JS_DupValue(ctx, argv[i]));
            queue.timers.push_back(
                {id, impl->now() + (repeat ? period : delay), period, JS_DupValue(ctx, argv[0]), std::move(args)});

            return JS_NewInt64(ctx, int64_t(id));
        }

        JSValue jsSetTimeout(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            return schedule(ctx, argc, argv, false);
        }

        JSValue jsSetInterval(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            return schedule(ctx, argc, argv, true);
        }

        JSValue jsClearTimer(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            const auto id = uint64_t(js::toI64(ctx, argv[0]));
            auto &timers = impl->timers.timers;
            auto it = std::remove_if(timers.begin(), timers.end(), [&](Timer &t) {
                if (t.id != id) return false;

                freeTimer(ctx, t);

                return true;
            });
            timers.erase(it, timers.end());

            return JS_UNDEFINED;
        }

        struct DueCall {
            JSValue fn;
            std::vector<JSValue> args;
        };

        DueCall takeCallback(JSContext *ctx, std::vector<Timer> &timers, size_t index, double now) {
            Timer &t = timers[index];
            if (t.period > 0) {
                t.fireAt = now + t.period;
                DueCall call{JS_DupValue(ctx, t.fn), {}};
                for (JSValue arg: t.args) call.args.push_back(JS_DupValue(ctx, arg));

                return call;
            }

            DueCall call{t.fn, std::move(t.args)};
            timers.erase(timers.begin() + std::ptrdiff_t(index));

            return call;
        }

        bool firesBefore(const Timer &a, const Timer &b) {
            return a.fireAt < b.fireAt || (a.fireAt == b.fireAt && a.id < b.id);
        }

        std::optional<size_t> nextDueTimer(const std::vector<Timer> &timers, double now, uint64_t firstNewId) {
            std::optional<size_t> next;
            for (size_t i = 0; i < timers.size(); ++i) {
                const Timer &t = timers[i];
                if (t.fireAt > now || t.id >= firstNewId) continue;

                if (!next || firesBefore(t, timers[*next])) next = i;
            }

            return next;
        }

        void runCallback(JSRuntime::Impl &impl, DueCall call) {
            JSContext *ctx = impl.ctx;
            const int argc = int(call.args.size());
            JS_FreeValue(
                ctx, js::callReportingErrors(ctx, call.fn, argc, argc ? call.args.data() : nullptr, "timer callback"));
            JS_FreeValue(ctx, call.fn);
            for (JSValue arg: call.args) JS_FreeValue(ctx, arg);
            drainMicrotasks(impl);
        }

        bool fireDueTimers(JSRuntime::Impl &impl, double now) {
            auto &timers = impl.timers.timers;
            const uint64_t firstNewId = impl.timers.nextId;
            bool fired = false;
            while (const std::optional<size_t> index = nextDueTimer(timers, now, firstNewId)) {
                runCallback(impl, takeCallback(impl.ctx, timers, *index, now));
                fired = true;
            }

            return fired;
        }

        bool anyTimerDue(const TimerQueue &queue, double now) {
            return earliestTimerFireAt(queue) <= now;
        }

        void reportPassLimitOnce(JSRuntime::Impl &impl) {
            if (impl.timers.passLimitReported) return;

            impl.timers.passLimitReported = true;
            CREACT_LOG_WARN("timer sweep hit the pass limit (%d), possible runaway setTimeout(0) chain in JS",
                            kTimerPassLimit);
        }
    }

    void installTimerGlobals(JSContext *ctx, JSValueConst global) {
        bindings::defineFunction<jsSetTimeout>(ctx, global, "setTimeout", 2);
        bindings::defineFunction<jsClearTimer>(ctx, global, "clearTimeout", 1);
        bindings::defineFunction<jsSetInterval>(ctx, global, "setInterval", 2);
        bindings::defineFunction<jsClearTimer>(ctx, global, "clearInterval", 1);
    }

    void runDueTimers(JSRuntime::Impl &impl) {
        const double start = impl.now();
        for (int pass = 0; pass < kTimerPassLimit; ++pass) {
            if (!fireDueTimers(impl, impl.now())) return;

            if (impl.now() - start >= kTimerBudgetMs) return;
        }

        if (anyTimerDue(impl.timers, impl.now())) reportPassLimitOnce(impl);
    }

    double earliestTimerFireAt(const TimerQueue &queue) {
        double earliest = std::numeric_limits<double>::infinity();
        for (const Timer &t: queue.timers) earliest = std::min(earliest, t.fireAt);

        return earliest;
    }

    void releaseTimers(JSContext *ctx, TimerQueue &queue) {
        for (Timer &t: queue.timers) freeTimer(ctx, t);
        queue.timers.clear();
    }
}
