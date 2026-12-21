#ifndef CREACT_ENGINE_SCHEDULING_PROMISE_REJECTIONS_H
#define CREACT_ENGINE_SCHEDULING_PROMISE_REJECTIONS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <vector>

namespace creact {
    struct Rejection {
        JSValue promise;
        JSValue reason;
    };

    struct UnhandledRejections {
        std::vector<Rejection> pending;
    };

    void trackPromiseRejections(JSRuntime::Impl &impl);

    void reportUnhandledRejections(JSRuntime::Impl &impl);

    void releaseRejections(JSContext *ctx, UnhandledRejections &rejections);
}

#endif
