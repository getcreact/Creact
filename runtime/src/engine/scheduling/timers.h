#ifndef CREACT_ENGINE_SCHEDULING_TIMERS_H
#define CREACT_ENGINE_SCHEDULING_TIMERS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>
#include <vector>

namespace creact {
    struct Timer {
        uint64_t id;
        double fireAt;
        double period;
        JSValue fn;
        std::vector<JSValue> args;
    };

    struct TimerQueue {
        std::vector<Timer> timers;
        uint64_t nextId = 1;
        bool passLimitReported = false;
        bool stringHandlerReported = false;
    };

    void installTimerGlobals(JSContext *ctx, JSValueConst global);

    void runDueTimers(JSRuntime::Impl &impl);

    double earliestTimerFireAt(const TimerQueue &queue);

    void releaseTimers(JSContext *ctx, TimerQueue &queue);
}

#endif
