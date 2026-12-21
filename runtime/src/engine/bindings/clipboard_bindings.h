#ifndef CREACT_ENGINE_BINDINGS_CLIPBOARD_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_CLIPBOARD_BINDINGS_H

#include "engine/bindings/web_state.h"
#include "engine/js_runtime.h"

#include <quickjs.h>

#include <cstdint>

namespace creact {
    void installClipboardBindings(JSContext *ctx, JSValueConst platform);

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const ClipboardText &read);

    void releaseClipboard(JSRuntime::Impl &impl);
}

#endif
