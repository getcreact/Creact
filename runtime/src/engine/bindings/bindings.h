#ifndef CREACT_ENGINE_BINDINGS_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_BINDINGS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

namespace creact {
    void installConsoleGlobals(JSContext *ctx, JSValueConst global);

    void installEngineTreeBindings(JSRuntime::Impl &impl);

    void installVarsBindings(JSRuntime::Impl &impl);

    void installCommandRingBindings(JSRuntime::Impl &impl);

    void installBridgeBindings(JSRuntime::Impl &impl);

    void installViewBindings(JSRuntime::Impl &impl);

    void installNodeGeometryBindings(JSRuntime::Impl &impl);

    void installTextInputBindings(JSRuntime::Impl &impl);

    void installInputBindings(JSRuntime::Impl &impl);
}

#endif
