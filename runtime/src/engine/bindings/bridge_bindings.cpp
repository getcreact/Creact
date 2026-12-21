#include "engine/bindings/bridge_bindings.h"

#include "creact/creact.hpp"
#include "engine/bindings/binding_support.h"
#include "engine/bindings/bindings.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <string>
#include <string_view>

namespace creact {
    namespace {
        void releaseCallbacks(JSContext *ctx, PendingQuery &query) {
            JS_FreeValue(ctx, query.resolve);
            JS_FreeValue(ctx, query.reject);
            query.resolve = JS_UNDEFINED;
            query.reject = JS_UNDEFINED;
        }

        void settle(const std::shared_ptr<PendingQuery> &query, bool ok, std::string_view result) {
            JSRuntime::Impl *impl = query->impl;
            if (query->settled || !impl) return;

            query->settled = true;
            impl->enterFromHost();
            JSContext *ctx = impl->ctx;
            JSValue arg = JS_NewStringLen(ctx, result.data(), result.size());
            JSValueConst args[1] = {arg};
            JS_FreeValue(ctx,
                         js::callReportingErrors(ctx, ok ? query->resolve : query->reject, 1, args, "query callback"));
            JS_FreeValue(ctx, arg);
            releaseCallbacks(ctx, *query);
            impl->queries.inFlight.erase(query);
        }

        JSValue jsDispatch(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || !impl->opts.router || argc < 1) return JS_UNDEFINED;

            js::BorrowedString json(ctx, argv[0]);
            impl->opts.router->onDispatch(json.view());

            return JS_UNDEFINED;
        }

        JSValue jsQuery(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || !impl->opts.router || argc < 4) return JS_UNDEFINED;

            if (!JS_IsFunction(ctx, argv[2]) || !JS_IsFunction(ctx, argv[3])) return JS_UNDEFINED;

            auto query = std::make_shared<PendingQuery>();
            query->impl = impl;
            query->resolve = JS_DupValue(ctx, argv[2]);
            query->reject = JS_DupValue(ctx, argv[3]);
            impl->queries.inFlight.insert(query);
            impl->opts.router->onQuery(js::toStdString(ctx, argv[0]), js::toStdString(ctx, argv[1]),
                                       [query](bool ok, std::string result) { settle(query, ok, result); });

            return JS_UNDEFINED;
        }

        JSValue jsSubscribe(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1 || !JS_IsFunction(ctx, argv[0])) return JS_NewInt64(ctx, 0);

            const uint64_t token = impl->bridge.nextToken++;
            impl->bridge.subscribers[token] = JS_DupValue(ctx, argv[0]);

            return JS_NewInt64(ctx, int64_t(token));
        }

        JSValue jsUnsubscribe(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            auto &subscribers = impl->bridge.subscribers;
            auto it = subscribers.find(uint64_t(js::toI64(ctx, argv[0])));
            if (it == subscribers.end()) return JS_UNDEFINED;

            JS_FreeValue(ctx, it->second);
            subscribers.erase(it);

            return JS_UNDEFINED;
        }
    }

    void installBridgeBindings(JSRuntime::Impl &impl) {
        JSContext *ctx = impl.ctx;
        JSValueConst ns = impl.nativeNs;
        bindings::defineFunction<jsDispatch>(ctx, ns, "dispatch", 1);
        bindings::defineFunction<jsQuery>(ctx, ns, "query", 4);
        bindings::defineFunction<jsSubscribe>(ctx, ns, "subscribe", 1);
        bindings::defineFunction<jsUnsubscribe>(ctx, ns, "unsubscribe", 1);
    }

    void abandonQueries(JSContext *ctx, PendingQueries &queries) {
        for (const auto &query: queries.inFlight) {
            if (!query->settled) releaseCallbacks(ctx, *query);

            query->settled = true;
            query->impl = nullptr;
        }
        queries.inFlight.clear();
    }
}
