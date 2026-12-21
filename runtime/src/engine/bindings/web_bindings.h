#ifndef CREACT_ENGINE_BINDINGS_WEB_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_WEB_BINDINGS_H

#include "engine/js_runtime.h"

namespace creact {
    void installWebBindings(JSRuntime::Impl &impl);

    void tickWebBindings(JSRuntime::Impl &impl);

    bool hasPendingWebWork(const JSRuntime::Impl &impl);

    void releaseWebBindings(JSRuntime::Impl &impl);
}

#endif
