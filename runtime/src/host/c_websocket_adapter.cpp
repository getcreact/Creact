#include "host/c_web_adapters.h"

#include "host/c_boundary.h"
#include "host/c_handles.h"

#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        struct CSocket {
            std::function<void(WebSocketEvent)> onEvent;
        };

        CHandles<CSocket> &sockets() {
            static CHandles<CSocket> open;

            return open;
        }

        void emit(const std::shared_ptr<CSocket> &socket, WebSocketEvent event) {
            if (socket && socket->onEvent) socket->onEvent(std::move(event));
        }

        void socketOpened(void *socket, const char *protocol, const char *extensions) {
            dropExceptions("a WebSocket open event", [&] {
                WebSocketEvent event;
                event.type = WebSocketEvent::Type::Open;
                event.protocol = orEmpty(protocol);
                event.extensions = orEmpty(extensions);
                emit(sockets().find(socket), std::move(event));
            });
        }

        void socketMessage(void *socket, const uint8_t *data, size_t len, bool binary) {
            dropExceptions("a WebSocket message event", [&] {
                WebSocketEvent event;
                event.type = WebSocketEvent::Type::Message;
                event.binary = binary;
                if (data && len) event.data.assign(data, data + len);

                emit(sockets().find(socket), std::move(event));
            });
        }

        void socketClosed(void *socket, int32_t code, const char *reason, bool wasClean) {
            dropExceptions("a WebSocket close event", [&] {
                WebSocketEvent event;
                event.type = WebSocketEvent::Type::Close;
                event.code = code;
                event.reason = orEmpty(reason);
                event.wasClean = wasClean;
                emit(sockets().close(socket), std::move(event));
            });
        }

        constexpr creact_websocket_events kSocketEvents = {
            sizeof(creact_websocket_events), &socketOpened, &socketMessage, &socketClosed
        };

        std::string secWebSocketProtocol(std::span<const std::string> protocols) {
            std::string out;
            for (const std::string &protocol: protocols) {
                if (!out.empty()) out += ',';

                out += protocol;
            }

            return out;
        }

        class CWebSocketClient {
        public:
            explicit CWebSocketClient(const creact_websocket_sink &sink) : sink_(sink) {}

            bool connect(uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                         std::function<void(WebSocketEvent)> onEvent) {
                void *handle = open_.open(id, std::make_shared<CSocket>(CSocket{std::move(onEvent)}));
                const std::string header = secWebSocketProtocol(protocols);
                if (sink_.connect(sink_.user, handle, url.c_str(), header.c_str(), &kSocketEvents)) return true;

                sockets().close(open_.take(id));

                return false;
            }

            bool send(uint64_t id, std::span<const uint8_t> data, bool binary) {
                void *handle = open_.live(id);

                return handle && sink_.send && sink_.send(sink_.user, handle, data.data(), data.size(), binary);
            }

            void close(uint64_t id, int32_t code, const std::string &reason) {
                void *handle = open_.live(id);
                if (handle && sink_.close) sink_.close(sink_.user, handle, code, reason.c_str());
            }

        private:
            creact_websocket_sink sink_;
            OpenHandles<CSocket> open_{sockets()};
        };
    }

    WebSocketSink cWebSocketSink(const creact_websocket_sink &sink) {
        if (!sink.connect) return {};

        auto client = std::make_shared<CWebSocketClient>(sink);
        WebSocketSink out;
        out.connect = [client](uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                               std::function<void(WebSocketEvent)> onEvent) {
            return client->connect(id, url, protocols, std::move(onEvent));
        };
        out.send = [client](uint64_t id, std::span<const uint8_t> data, bool binary) {
            return client->send(id, data, binary);
        };
        out.close = [client](uint64_t id, int32_t code, const std::string &reason) { client->close(id, code, reason); };

        return out;
    }
}
