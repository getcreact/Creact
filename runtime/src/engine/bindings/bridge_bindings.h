#ifndef CREACT_ENGINE_BINDINGS_BRIDGE_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_BRIDGE_BINDINGS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

#include <memory>
#include <unordered_set>

namespace creact {
    struct PendingQuery {
        JSRuntime::Impl *impl = nullptr;
        JSValue resolve = JS_UNDEFINED;
        JSValue reject = JS_UNDEFINED;
        bool settled = false;
    };

    struct PendingQueries {
        std::unordered_set<std::shared_ptr<PendingQuery>> inFlight;
    };

    void abandonQueries(JSContext *ctx, PendingQueries &queries);
}

#endif
