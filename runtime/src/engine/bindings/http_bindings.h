#ifndef CREACT_ENGINE_BINDINGS_HTTP_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_HTTP_BINDINGS_H

#include "creact/creact.hpp"
#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>

namespace creact {
    void installHttpBindings(JSContext *ctx, JSValueConst platform);

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const HttpResponse &response);

    void releaseHttp(JSRuntime::Impl &impl);
}

#endif
