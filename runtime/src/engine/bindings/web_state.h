#ifndef CREACT_ENGINE_BINDINGS_WEB_STATE_H
#define CREACT_ENGINE_BINDINGS_WEB_STATE_H

#include "engine/bindings/storage_writer.h"
#include "engine/bindings/web_platform.h"

#include <quickjs.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace creact {
    struct ClipboardText {
        std::optional<std::string> text;
    };

    struct WebCompletion {
        uint64_t id = 0;
        std::variant<HttpResponse, WebSocketEvent, ClipboardText> payload;
    };

    struct WebInbox {
        std::mutex mu;
        std::vector<WebCompletion> items;
        std::mutex wakeMu;
        IWebPlatform *wakeTarget = nullptr;

        void post(WebCompletion completion) {
            {
                std::lock_guard<std::mutex> lock(mu);
                items.push_back(std::move(completion));
            }

            std::lock_guard<std::mutex> lock(wakeMu);
            if (wakeTarget) wakeTarget->wake();
        }

        void stopWaking() {
            std::lock_guard<std::mutex> lock(wakeMu);
            wakeTarget = nullptr;
        }
    };

    class PendingCallbacks {
    public:
        void add(JSContext *ctx, uint64_t id, JSValueConst fn) {
            JSValue &slot = fns_.try_emplace(id, JS_UNDEFINED).first->second;
            JS_FreeValue(ctx, std::exchange(slot, JS_DupValue(ctx, fn)));
        }

        bool contains(uint64_t id) const { return fns_.contains(id); }

        JSValue take(uint64_t id) {
            auto node = fns_.extract(id);

            return node ? node.mapped() : JS_UNDEFINED;
        }

        std::vector<uint64_t> releaseAll(JSContext *ctx) {
            std::vector<uint64_t> released;
            for (auto &[id, fn]: std::exchange(fns_, {})) {
                JS_FreeValue(ctx, fn);
                released.push_back(id);
            }

            return released;
        }

    private:
        std::unordered_map<uint64_t, JSValue> fns_;
    };

    struct WebStorage {
        bool loaded = false;
        std::optional<std::string> snapshot;
        bool dirty = false;
        StorageWriter writer;
    };

    struct WebSocketEntry {
        JSValue onEvent = JS_UNDEFINED;
        bool open = false;
    };

    struct WebState {
        std::shared_ptr<WebInbox> inbox = std::make_shared<WebInbox>();
        PendingCallbacks http;
        PendingCallbacks clipboardReads;
        std::unordered_map<uint64_t, WebSocketEntry> sockets;
        WebStorage storage;

        template<typename Payload>
        auto completer(uint64_t id) const {
            return [inbox = std::weak_ptr<WebInbox>(inbox), id](Payload payload) {
                if (const std::shared_ptr<WebInbox> live = inbox.lock()) live->post({id, std::move(payload)});
            };
        }
    };

    uint64_t nextWebId();

    WebState *webState(JSContext *ctx);

    IWebPlatform *webPlatform(JSContext *ctx);
}

#endif
