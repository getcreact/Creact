#include "engine/scheduling/bridge_pump.h"

#include "engine/js_exceptions.h"
#include "engine/runtime_impl.h"

namespace creact {
    namespace {
        std::vector<JSValue> snapshotSubscribers(JSContext *ctx, const BridgeEvents &events) {
            std::vector<JSValue> fns;
            fns.reserve(events.subscribers.size());
            for ([[maybe_unused]] const auto &[token, fn]: events.subscribers) {
                fns.push_back(JS_DupValue(ctx, fn));
            }

            return fns;
        }

        void deliver(JSContext *ctx, const BridgeEvents &events, std::string_view json) {
            JSValue arg = JS_NewStringLen(ctx, json.data(), json.size());
            for (JSValue fn: snapshotSubscribers(ctx, events)) {
                JSValueConst args[1] = {arg};
                JS_FreeValue(ctx, js::callReportingErrors(ctx, fn, 1, args, "bridge subscriber"));
                JS_FreeValue(ctx, fn);
            }
            JS_FreeValue(ctx, arg);
        }

        bool nobodyListens(const BridgeEvents &events) {
            return events.subscribers.empty();
        }
    }

    void deliverBridgeEvents(JSRuntime::Impl &impl) {
        BridgeEvents &events = impl.bridge;
        {
            std::lock_guard<std::mutex> g(events.pendingMu);
            events.delivering.swap(events.pending);
        }
        for (const std::string &json: events.delivering) {
            if (nobodyListens(events)) continue;

            deliver(impl.ctx, events, json);
        }
        events.delivering.clear();
    }

    bool hasPendingBridgeEvents(const BridgeEvents &events) {
        std::lock_guard<std::mutex> g(events.pendingMu);

        return !events.pending.empty();
    }

    void releaseBridgeEvents(JSContext *ctx, BridgeEvents &events) {
        for ([[maybe_unused]] auto &[token, fn]: events.subscribers) {
            JS_FreeValue(ctx, fn);
        }
        events.subscribers.clear();
        std::lock_guard<std::mutex> g(events.pendingMu);
        events.pending.clear();
    }
}
