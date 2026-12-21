#include "engine/js_exceptions.h"

#include "diagnostics/log.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <string>

namespace creact::js {
    namespace {
        constexpr int64_t kHeapExhaustedSlackBytes = 64 * 1024;
        constexpr double kIncidentQuietMs = 500.0;

        bool hasNoValue(JSValueConst exc) {
            return JS_IsUndefined(exc) || JS_IsNull(exc) || JS_IsUninitialized(exc);
        }

        const char *missingValueKind(JSValueConst exc) {
            if (JS_IsUninitialized(exc)) return "none was set";
            if (JS_IsNull(exc)) return "null";

            return "undefined";
        }

        bool heapExhausted(const JSMemoryUsage &usage) {
            return usage.malloc_limit > 0 && usage.malloc_size + kHeapExhaustedSlackBytes >= usage.malloc_limit;
        }

        std::string describeMissingValue(JSContext *ctx, JSValueConst exc) {
            JSMemoryUsage usage{};
            JS_ComputeMemoryUsage(JS_GetRuntime(ctx), &usage);
            std::string out = std::string("no exception value (") + missingValueKind(exc) + "); JS heap " +
                              std::to_string(usage.malloc_size) + " bytes in use";
            if (usage.malloc_limit > 0) out += " of a " + std::to_string(usage.malloc_limit) + "-byte limit";
            out += ", " + std::to_string(usage.obj_count) + " objects";
            if (heapExhausted(usage)) {
                out += "; the heap limit is exhausted, so QuickJS could not allocate the error object. Something in "
                       "JS keeps allocating and holding on to memory";
            }

            return out;
        }

        std::string describeException(JSContext *ctx, JSValueConst exc) {
            if (hasNoValue(exc)) return describeMissingValue(ctx, exc);

            return describeWithStack(ctx, exc);
        }

        void closeQuietIncident(JSContext *ctx) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || !impl->throwIncident.open) return;

            ThrowIncident &incident = impl->throwIncident;
            if (impl->now() - incident.lastMs < kIncidentQuietMs) return;

            CREACT_LOG_WARN("JS calls succeed again; %llu later exceptions with no value were not logged",
                            static_cast<unsigned long long>(incident.suppressed));
            incident = ThrowIncident{};
        }

        bool continuesIncident(JSContext *ctx) {
            auto *impl = runtimeImpl(ctx);
            if (!impl) return false;

            ThrowIncident &incident = impl->throwIncident;
            incident.lastMs = impl->now();
            if (!incident.open) {
                incident.open = true;

                return false;
            }

            ++incident.suppressed;

            return true;
        }
    }

    std::string formatException(JSContext *ctx) {
        if (!ctx) return "no context";

        JSValue exc = JS_GetException(ctx);
        std::string out = describeException(ctx, exc);
        JS_FreeValue(ctx, exc);

        return out;
    }

    void reportException(JSContext *ctx, const char *what) {
        JSValue exc = JS_GetException(ctx);
        if (!hasNoValue(exc)) {
            closeQuietIncident(ctx);
            CREACT_LOG_WARN("%s threw: %s", what, describeException(ctx, exc).c_str());
            JS_FreeValue(ctx, exc);

            return;
        }

        if (continuesIncident(ctx)) return;

        CREACT_LOG_ERROR("%s threw: %s; further exceptions with no value are not logged until none has occurred "
                         "for %.0f ms",
                         what, describeMissingValue(ctx, exc).c_str(), kIncidentQuietMs);
    }

    void noteCallSucceeded(JSContext *ctx) {
        closeQuietIncident(ctx);
    }

    JSValue callReportingErrors(JSContext *ctx, JSValueConst fn, int argc, JSValueConst *argv, const char *what) {
        JSValue result = JS_Call(ctx, fn, JS_UNDEFINED, argc, argv);
        if (!JS_IsException(result)) {
            noteCallSucceeded(ctx);

            return result;
        }

        reportException(ctx, what);

        return JS_UNDEFINED;
    }
}
