#include "engine/bindings/web_bindings.h"

#include "creact/version.h"
#include "engine/bindings/binding_support.h"
#include "engine/bindings/clipboard_bindings.h"
#include "engine/bindings/crypto_bindings.h"
#include "engine/bindings/http_bindings.h"
#include "engine/bindings/storage_bindings.h"
#include "engine/bindings/web_socket_bindings.h"
#include "engine/bindings/web_state.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"
#include "engine/scheduling/microtasks.h"

#include <algorithm>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace creact {
    namespace {
        std::string versionString() {
            return std::to_string(CREACT_VERSION_MAJOR) + "." + std::to_string(CREACT_VERSION_MINOR) + "." +
                   std::to_string(CREACT_VERSION_PATCH);
        }

        JSValue jsOpenUrl(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IWebPlatform *platform = webPlatform(ctx);

            return JS_NewBool(ctx, platform && argc >= 1 && platform->openUrl(js::toStdString(ctx, argv[0])));
        }

        JSValue jsHardwareConcurrency(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            return JS_NewInt32(ctx, int32_t(std::max(1u, std::thread::hardware_concurrency())));
        }

        std::vector<WebCompletion> takeCompletions(WebInbox &inbox) {
            std::lock_guard<std::mutex> lock(inbox.mu);

            return std::exchange(inbox.items, {});
        }
    }

    void installWebBindings(JSRuntime::Impl &impl) {
        impl.web = std::make_unique<WebState>();
        impl.web->inbox->wakeTarget = impl.opts.platform;
        JSContext *ctx = impl.ctx;
        JSValue platform = JS_NewObject(ctx);
        bindings::defineFunction<jsOpenUrl>(ctx, platform, "openUrl", 1);
        installClipboardBindings(ctx, platform);
        bindings::defineFunction<jsHardwareConcurrency>(ctx, platform, "hardwareConcurrency", 0);
        installCryptoBindings(ctx, platform);
        installStorageBindings(ctx, platform);
        installHttpBindings(ctx, platform);
        installWebSocketBindings(ctx, platform);
        const std::string version = versionString();
        JS_DefinePropertyValueStr(ctx, platform, "version", JS_NewStringLen(ctx, version.data(), version.size()),
                                  JS_PROP_ENUMERABLE);
        JS_SetPropertyStr(ctx, impl.global, "__cr_platform", platform);
    }

    void tickWebBindings(JSRuntime::Impl &impl) {
        if (!impl.web) return;

        const std::vector<WebCompletion> items = takeCompletions(*impl.web->inbox);
        for (const WebCompletion &c: items) {
            if (!impl.web) break;

            std::visit([&](const auto &payload) { deliverCompletion(impl, c.id, payload); }, c.payload);
        }

        if (!items.empty()) drainMicrotasks(impl);

        flushStorage(impl);
    }

    bool hasPendingWebWork(const JSRuntime::Impl &impl) {
        if (!impl.web) return false;

        std::lock_guard<std::mutex> lock(impl.web->inbox->mu);

        return !impl.web->inbox->items.empty();
    }

    void releaseWebBindings(JSRuntime::Impl &impl) {
        if (!impl.web) return;

        impl.web->inbox->stopWaking();
        flushStorage(impl);
        releaseHttp(impl);
        releaseWebSockets(impl);
        releaseClipboard(impl);
        takeCompletions(*impl.web->inbox);
        impl.web.reset();
    }
}
