#include "engine/bindings/web_socket_bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/bindings/net_values.h"
#include "engine/bindings/web_state.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr int32_t kNormalClosure = 1000;
        constexpr int32_t kGoingAway = 1001;

        JSValue messageData(JSContext *ctx, const WebSocketEvent &e) {
            if (e.binary) return net::newArrayBuffer(ctx, e.data);

            return JS_NewStringLen(ctx, reinterpret_cast<const char *>(e.data.data()), e.data.size());
        }

        JSValue socketEventObject(JSContext *ctx, const WebSocketEvent &e) {
            JSValue obj = JS_NewObject(ctx);
            switch (e.type) {
                case WebSocketEvent::Type::Open:
                    JS_SetPropertyStr(ctx, obj, "type", JS_NewString(ctx, "open"));
                    JS_SetPropertyStr(ctx, obj, "protocol", net::newString(ctx, e.protocol));
                    JS_SetPropertyStr(ctx, obj, "extensions", net::newString(ctx, e.extensions));
                    break;
                case WebSocketEvent::Type::Message:
                    JS_SetPropertyStr(ctx, obj, "type", JS_NewString(ctx, "message"));
                    JS_SetPropertyStr(ctx, obj, "data", messageData(ctx, e));
                    break;
                case WebSocketEvent::Type::Close:
                    JS_SetPropertyStr(ctx, obj, "type", JS_NewString(ctx, "close"));
                    JS_SetPropertyStr(ctx, obj, "code", JS_NewInt32(ctx, e.code));
                    JS_SetPropertyStr(ctx, obj, "reason", net::newString(ctx, e.reason));
                    JS_SetPropertyStr(ctx, obj, "wasClean", JS_NewBool(ctx, e.wasClean));
                    break;
            }

            return obj;
        }

        JSValue jsWebSocketAvailable(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            IWebPlatform *platform = webPlatform(ctx);

            return JS_NewBool(ctx, platform && platform->webSocketAvailable());
        }

        bool connectSocket(IWebPlatform &platform, const WebState &web, uint64_t id, const std::string &url,
                           const std::vector<std::string> &protocols) {
            try {
                return platform.webSocketConnect(id, url, protocols, web.completer<WebSocketEvent>(id));
            } catch (...) {
                return false;
            }
        }

        JSValue jsWebSocketConnect(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            IWebPlatform *platform = webPlatform(ctx);
            if (!web || argc < 3 || !JS_IsFunction(ctx, argv[2])) {
                return JS_ThrowTypeError(ctx, "webSocketConnect(url, protocols, onEvent)");
            }

            if (!platform || !platform->webSocketAvailable()) return JS_NewInt32(ctx, 0);

            const std::string url = js::toStdString(ctx, argv[0]);
            const std::optional<std::vector<std::string>> protocols = net::readStringArray(ctx, argv[1]);
            if (!protocols) return JS_EXCEPTION;

            const uint64_t id = nextWebId();
            web->sockets[id].onEvent = JS_DupValue(ctx, argv[2]);
            if (connectSocket(*platform, *web, id, url, *protocols)) return net::newId(ctx, id);

            auto node = web->sockets.extract(id);
            JS_FreeValue(ctx, node.mapped().onEvent);

            return JS_NewInt32(ctx, 0);
        }

        JSValue sendText(JSContext *ctx, IWebPlatform &platform, uint64_t id, JSValueConst text) {
            const js::BorrowedString utf8(ctx, text);
            const auto *data = reinterpret_cast<const uint8_t *>(utf8.data());

            return JS_NewBool(ctx, platform.webSocketSend(id, {data, utf8.size()}, false));
        }

        JSValue sendBytes(JSContext *ctx, IWebPlatform &platform, uint64_t id, JSValueConst value) {
            std::vector<uint8_t> bytes;
            const net::Bytes read = net::bytesOf(ctx, value, bytes);
            if (read == net::Bytes::Threw) return JS_EXCEPTION;

            if (read == net::Bytes::NotBytes) return JS_FALSE;

            return JS_NewBool(ctx, platform.webSocketSend(id, bytes, true));
        }

        JSValue jsWebSocketSend(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            IWebPlatform *platform = webPlatform(ctx);
            if (!web || !platform || argc < 2) return JS_FALSE;

            const uint64_t id = net::idArg(ctx, argv[0]);
            const auto it = web->sockets.find(id);
            if (it == web->sockets.end() || !it->second.open) return JS_FALSE;

            if (JS_IsString(argv[1])) return sendText(ctx, *platform, id, argv[1]);

            return sendBytes(ctx, *platform, id, argv[1]);
        }

        JSValue jsWebSocketClose(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            IWebPlatform *platform = webPlatform(ctx);
            if (!web || !platform || argc < 1) return JS_UNDEFINED;

            const uint64_t id = net::idArg(ctx, argv[0]);
            if (!web->sockets.contains(id)) return JS_UNDEFINED;

            const int64_t code = argc >= 2 && !JS_IsUndefined(argv[1]) ? js::toI64(ctx, argv[1]) : kNormalClosure;
            const std::string reason = argc >= 3 ? js::toStdString(ctx, argv[2]) : std::string();
            platform->webSocketClose(id, int32_t(code), reason);

            return JS_UNDEFINED;
        }
    }

    void installWebSocketBindings(JSContext *ctx, JSValueConst platform) {
        bindings::defineFunction<jsWebSocketAvailable>(ctx, platform, "webSocketAvailable", 0);
        bindings::defineFunction<jsWebSocketConnect>(ctx, platform, "webSocketConnect", 3);
        bindings::defineFunction<jsWebSocketSend>(ctx, platform, "webSocketSend", 2);
        bindings::defineFunction<jsWebSocketClose>(ctx, platform, "webSocketClose", 3);
    }

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const WebSocketEvent &event) {
        auto &sockets = impl.web->sockets;
        const auto it = sockets.find(id);
        if (it == sockets.end()) return;

        JSContext *ctx = impl.ctx;
        JSValue fn = JS_DupValue(ctx, it->second.onEvent);
        if (event.type == WebSocketEvent::Type::Open) it->second.open = true;

        if (event.type == WebSocketEvent::Type::Close) {
            JS_FreeValue(ctx, it->second.onEvent);
            sockets.erase(it);
        }

        net::callAndFree(ctx, fn, socketEventObject(ctx, event), "WebSocket callback");
    }

    void releaseWebSockets(JSRuntime::Impl &impl) {
        IWebPlatform *platform = impl.opts.platform;
        for (auto &[id, entry]: std::exchange(impl.web->sockets, {})) {
            JS_FreeValue(impl.ctx, entry.onEvent);
            if (platform) {
                net::cancelReportingErrors("webSocketClose", [&] { platform->webSocketClose(id, kGoingAway, ""); });
            }
        }
    }
}
