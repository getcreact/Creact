#include "engine/bindings/http_bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/bindings/net_values.h"
#include "engine/bindings/web_state.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        bool readProperty(JSContext *ctx, JSValueConst obj, const char *name, auto read) {
            JSValue v = JS_GetPropertyStr(ctx, obj, name);
            if (JS_IsException(v)) return false;

            const bool ok = read(v);
            JS_FreeValue(ctx, v);

            return ok;
        }

        auto intoString(JSContext *ctx, std::string &out) {
            return [ctx, &out](JSValueConst v) {
                out = js::toStdString(ctx, v);

                return true;
            };
        }

        auto intoStringArray(JSContext *ctx, std::optional<std::vector<std::string>> &out) {
            return [ctx, &out](JSValueConst v) {
                out = net::readStringArray(ctx, v);

                return out.has_value();
            };
        }

        auto intoBytes(JSContext *ctx, std::vector<uint8_t> &out) {
            return [ctx, &out](JSValueConst v) { return net::bytesOf(ctx, v, out) != net::Bytes::Threw; };
        }

        auto intoInteger(JSContext *ctx, int64_t &out) {
            return [ctx, &out](JSValueConst v) {
                out = js::toI64(ctx, v);

                return true;
            };
        }

        creact_http_redirect redirectMode(std::string_view mode) {
            if (mode == "error") return CREACT_HTTP_REDIRECT_ERROR;

            return mode == "manual" ? CREACT_HTTP_REDIRECT_MANUAL : CREACT_HTTP_REDIRECT_FOLLOW;
        }

        std::vector<HttpHeader> headerPairs(const std::vector<std::string> &flat) {
            std::vector<HttpHeader> headers;
            for (size_t i = 0; i + 1 < flat.size(); i += 2) headers.push_back({flat[i], flat[i + 1]});

            return headers;
        }

        int32_t timeoutOf(int64_t timeoutMs) {
            if (timeoutMs <= 0) return 0;

            return int32_t(std::min<int64_t>(timeoutMs, std::numeric_limits<int32_t>::max()));
        }

        std::optional<HttpRequest> readRequest(JSContext *ctx, JSValueConst init) {
            HttpRequest req;
            std::optional<std::vector<std::string>> flatHeaders;
            std::string redirect;
            int64_t timeoutMs = 0;
            const bool read = readProperty(ctx, init, "method", intoString(ctx, req.method)) &&
                              readProperty(ctx, init, "url", intoString(ctx, req.url)) &&
                              readProperty(ctx, init, "headers", intoStringArray(ctx, flatHeaders)) &&
                              readProperty(ctx, init, "body", intoBytes(ctx, req.body)) &&
                              readProperty(ctx, init, "redirect", intoString(ctx, redirect)) &&
                              readProperty(ctx, init, "timeoutMs", intoInteger(ctx, timeoutMs));
            if (!read) return std::nullopt;

            req.headers = headerPairs(*flatHeaders);
            req.redirect = redirectMode(redirect);
            req.timeoutMs = timeoutOf(timeoutMs);

            return req;
        }

        JSValue headerArray(JSContext *ctx, std::span<const HttpHeader> headers) {
            JSValue out = JS_NewArray(ctx);
            uint32_t i = 0;
            for (const HttpHeader &h: headers) {
                JS_SetPropertyUint32(ctx, out, i++, net::newString(ctx, h.name));
                JS_SetPropertyUint32(ctx, out, i++, net::newString(ctx, h.value));
            }

            return out;
        }

        JSValue responseObject(JSContext *ctx, const HttpResponse &r) {
            JSValue obj = JS_NewObject(ctx);
            JS_SetPropertyStr(ctx, obj, "status", JS_NewInt32(ctx, r.status));
            JS_SetPropertyStr(ctx, obj, "statusText", net::newString(ctx, r.statusText));
            JS_SetPropertyStr(ctx, obj, "url", net::newString(ctx, r.url));
            JS_SetPropertyStr(ctx, obj, "headers", headerArray(ctx, r.headers));
            JS_SetPropertyStr(ctx, obj, "body", net::newArrayBuffer(ctx, r.body));
            JS_SetPropertyStr(ctx, obj, "redirected", JS_NewBool(ctx, r.redirected));
            JS_SetPropertyStr(ctx, obj, "error", net::newString(ctx, r.error));

            return obj;
        }

        JSValue jsHttpAvailable(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            IWebPlatform *platform = webPlatform(ctx);

            return JS_NewBool(ctx, platform && platform->httpAvailable());
        }

        JSValue jsHttpFetch(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            if (!web || argc < 2 || !JS_IsObject(argv[0]) || !JS_IsFunction(ctx, argv[1])) {
                return JS_ThrowTypeError(ctx, "httpFetch(request, done)");
            }

            std::optional<HttpRequest> request = readRequest(ctx, argv[0]);
            if (!request) return JS_EXCEPTION;

            const uint64_t id = nextWebId();
            web->http.add(ctx, id, argv[1]);
            auto done = web->completer<HttpResponse>(id);
            IWebPlatform *platform = webPlatform(ctx);
            try {
                if (platform) platform->httpFetch(id, std::move(*request), std::move(done));
                else done(HttpResponse{.error = "no HTTP sink"});
            } catch (...) {
                JS_FreeValue(ctx, web->http.take(id));

                throw;
            }

            return net::newId(ctx, id);
        }

        JSValue jsHttpCancel(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            if (!web || argc < 1) return JS_UNDEFINED;

            const uint64_t id = net::idArg(ctx, argv[0]);
            if (!web->http.contains(id)) return JS_UNDEFINED;

            JS_FreeValue(ctx, web->http.take(id));
            if (IWebPlatform *platform = webPlatform(ctx)) platform->httpCancel(id);

            return JS_UNDEFINED;
        }
    }

    void installHttpBindings(JSContext *ctx, JSValueConst platform) {
        bindings::defineFunction<jsHttpAvailable>(ctx, platform, "httpAvailable", 0);
        bindings::defineFunction<jsHttpFetch>(ctx, platform, "httpFetch", 2);
        bindings::defineFunction<jsHttpCancel>(ctx, platform, "httpCancel", 1);
    }

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const HttpResponse &response) {
        JSValue fn = impl.web->http.take(id);
        if (!JS_IsUndefined(fn)) net::callAndFree(impl.ctx, fn, responseObject(impl.ctx, response), "fetch callback");
    }

    void releaseHttp(JSRuntime::Impl &impl) {
        IWebPlatform *platform = impl.opts.platform;
        for (const uint64_t id: impl.web->http.releaseAll(impl.ctx)) {
            if (platform) net::cancelReportingErrors("httpCancel", [&] { platform->httpCancel(id); });
        }
    }
}
