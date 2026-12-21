#ifndef CREACT_ENGINE_BINDINGS_BINDING_SUPPORT_H
#define CREACT_ENGINE_BINDINGS_BINDING_SUPPORT_H

#include "engine/runtime_impl.h"

#include <quickjs.h>

#include <exception>

namespace creact::bindings {
    inline IPrimitiveDriver *driverFor(JSContext *ctx, int argc, int required) {
        auto *impl = runtimeImpl(ctx);

        return impl && argc >= required ? impl->opts.driver : nullptr;
    }

    template<JSCFunction *Fn>
    JSValue guarded(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
        try {
            return Fn(ctx, self, argc, argv);
        } catch (const std::exception &e) {
            return JS_ThrowInternalError(ctx, "native error: %s", e.what());
        } catch (...) {
            return JS_ThrowInternalError(ctx, "native error");
        }
    }

    template<JSCFunction *Fn>
    void defineFunction(JSContext *ctx, JSValueConst target, const char *name, int length) {
        JS_SetPropertyStr(ctx, target, name, JS_NewCFunction(ctx, guarded<Fn>, name, length));
    }
}

#endif
