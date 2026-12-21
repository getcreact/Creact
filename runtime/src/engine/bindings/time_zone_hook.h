#ifndef CREACT_ENGINE_BINDINGS_TIME_ZONE_HOOK_H
#define CREACT_ENGINE_BINDINGS_TIME_ZONE_HOOK_H

#include "engine/js_runtime.h"

namespace creact {
    void installTimeZoneHook(JSRuntime::Impl &impl);

    void releaseTimeZoneHook(JSRuntime::Impl &impl);

    bool timeZoneHookAvailable();
}

#endif
