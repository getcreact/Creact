#ifndef CREACT_ENGINE_BINDINGS_STORAGE_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_STORAGE_BINDINGS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

namespace creact {
    void installStorageBindings(JSContext *ctx, JSValueConst platform);

    void flushStorage(JSRuntime::Impl &impl);
}

#endif
