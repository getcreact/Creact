#ifndef CREACT_ENGINE_BINDINGS_WEB_SOCKET_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_WEB_SOCKET_BINDINGS_H

#include "creact/creact.hpp"
#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>

namespace creact {
    void installWebSocketBindings(JSContext *ctx, JSValueConst platform);

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const WebSocketEvent &event);

    void releaseWebSockets(JSRuntime::Impl &impl);
}

#endif
