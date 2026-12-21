#ifndef CREACT_ENGINE_SCHEDULING_MICROTASKS_H
#define CREACT_ENGINE_SCHEDULING_MICROTASKS_H

#include "engine/js_runtime.h"

#include <quickjs.h>

namespace creact {
    void installMicrotaskGlobals(JSContext *ctx, JSValueConst global);

    void drainMicrotasks(JSRuntime::Impl &impl);
}

#endif
