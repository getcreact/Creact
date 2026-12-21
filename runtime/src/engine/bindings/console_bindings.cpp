#include "engine/bindings/bindings.h"

#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <string>

namespace creact {
    namespace {
        std::string stringifyObject(JSContext *ctx, JSValueConst value) {
            JSValue json = JS_JSONStringify(ctx, value, JS_UNDEFINED, JS_UNDEFINED);
            if (JS_IsException(json)) {
                js::clearPendingException(ctx);

                return "[unstringifiable]";
            }

            std::string out = js::describe(ctx, json);
            JS_FreeValue(ctx, json);

            return out;
        }

        std::string formatArg(JSContext *ctx, JSValueConst value) {
            if (JS_IsError(value)) return js::describeWithStack(ctx, value);

            if (JS_IsObject(value)) return stringifyObject(ctx, value);

            return js::describe(ctx, value);
        }

        JSValue logLine(JSContext *ctx, int argc, JSValueConst *argv, diag::LogLevel level) {
            std::string line;
            for (int i = 0; i < argc; ++i) {
                if (i) line.push_back(' ');

                line += formatArg(ctx, argv[i]);
            }
            diag::log(level, "[js] %s", line.c_str());

            return JS_UNDEFINED;
        }

        template<diag::LogLevel Level>
        JSValue jsConsole(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            return logLine(ctx, argc, argv, Level);
        }

        JSValue jsPerfNow(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            auto *impl = runtimeImpl(ctx);

            return JS_NewFloat64(ctx, impl ? impl->now() : 0.0);
        }
    }

    void installConsoleGlobals(JSContext *ctx, JSValueConst global) {
        JSValue console = JS_NewObject(ctx);
        bindings::defineFunction<jsConsole<diag::LogLevel::Info>>(ctx, console, "log", 1);
        bindings::defineFunction<jsConsole<diag::LogLevel::Info>>(ctx, console, "info", 1);
        bindings::defineFunction<jsConsole<diag::LogLevel::Warn>>(ctx, console, "warn", 1);
        bindings::defineFunction<jsConsole<diag::LogLevel::Error>>(ctx, console, "error", 1);
        bindings::defineFunction<jsConsole<diag::LogLevel::Debug>>(ctx, console, "debug", 1);
        JS_SetPropertyStr(ctx, global, "console", console);

        JSValue performance = JS_NewObject(ctx);
        bindings::defineFunction<jsPerfNow>(ctx, performance, "now", 0);
        JS_SetPropertyStr(ctx, global, "performance", performance);
    }
}
