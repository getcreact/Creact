#include "engine/bindings/bindings.h"

#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

namespace creact {
    namespace {
        JSValue varsObject(JSContext *ctx, JSValueConst global, bool replace) {
            JSValue vars = replace ? JS_UNDEFINED : JS_GetPropertyStr(ctx, global, "__cr_vars");
            if (JS_IsObject(vars)) return vars;

            JS_FreeValue(ctx, vars);
            vars = JS_NewObject(ctx);
            JS_SetPropertyStr(ctx, global, "__cr_vars", JS_DupValue(ctx, vars));

            return vars;
        }

        const char *withoutCustomPropertyPrefix(const char *name) {
            return name[0] == '-' && name[1] == '-' ? name + 2 : name;
        }

        JSValue varText(JSContext *ctx, JSValueConst value) {
            if (JS_IsString(value)) return JS_DupValue(ctx, value);

            if (JS_IsNumber(value)) return JS_ToString(ctx, value);

            return JS_UNDEFINED;
        }

        void copyVar(JSContext *ctx, JSValueConst vars, JSValueConst parsed, JSAtom name) {
            const char *key = JS_AtomToCString(ctx, name);
            if (!key) {
                js::clearPendingException(ctx);

                return;
            }

            JSValue value = JS_GetProperty(ctx, parsed, name);
            JSValue text = varText(ctx, value);
            if (JS_IsException(value) || JS_IsException(text)) js::clearPendingException(ctx);
            else if (!JS_IsUndefined(text)) JS_SetPropertyStr(ctx, vars, withoutCustomPropertyPrefix(key), text);

            JS_FreeValue(ctx, value);
            JS_FreeCString(ctx, key);
        }

        void copyVars(JSContext *ctx, JSValueConst vars, JSValueConst parsed) {
            JSPropertyEnum *names = nullptr;
            uint32_t count = 0;
            if (JS_GetOwnPropertyNames(ctx, &names, &count, parsed, JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY) != 0) {
                js::clearPendingException(ctx);

                return;
            }

            for (uint32_t i = 0; i < count; ++i) copyVar(ctx, vars, parsed, names[i].atom);
            JS_FreePropertyEnum(ctx, names, count);
        }

        void notifyVarsChanged(JSContext *ctx, JSValueConst global) {
            JSValue hook = JS_GetPropertyStr(ctx, global, "__cr_onVarsChanged");
            if (JS_IsFunction(ctx, hook)) {
                JS_FreeValue(ctx, js::callReportingErrors(ctx, hook, 0, nullptr, "__cr_onVarsChanged"));
            }

            JS_FreeValue(ctx, hook);
        }

        JSValue jsSetVars(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            js::BorrowedString json(ctx, argv[0]);
            if (json.size() == 0) return JS_UNDEFINED;

            const bool replace = argc >= 2 && JS_ToBool(ctx, argv[1]) > 0;
            JSValue parsed = JS_ParseJSON(ctx, json.data(), json.size(), "<setVars>");
            if (JS_IsException(parsed)) {
                CREACT_LOG_WARN("setVars: JSON parse failed: %s", js::formatException(ctx).c_str());

                return JS_UNDEFINED;
            }

            if (JS_IsObject(parsed)) {
                JSValue vars = varsObject(ctx, impl->global, replace);
                copyVars(ctx, vars, parsed);
                JS_FreeValue(ctx, vars);
                notifyVarsChanged(ctx, impl->global);
            }

            JS_FreeValue(ctx, parsed);

            return JS_UNDEFINED;
        }
    }

    void installVarsBindings(JSRuntime::Impl &impl) {
        bindings::defineFunction<jsSetVars>(impl.ctx, impl.engineNs, "setVars", 2);
    }
}
