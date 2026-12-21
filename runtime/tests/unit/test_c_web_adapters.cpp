#include <doctest/doctest.h>

#include "host/c_web_adapters.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct FakeSocketServer {
            bool closeInsideConnect = false;
            bool acceptConnect = true;
            void *socket = nullptr;
            const creact_websocket_events *events = nullptr;
            std::string protocolHeader;
            int sends = 0;
            int closes = 0;

            static bool connect(void *user, void *socket, const char *, const char *secWebSocketProtocol,
                                const creact_websocket_events *events) {
                auto *self = static_cast<FakeSocketServer *>(user);
                self->protocolHeader = secWebSocketProtocol;
                self->socket = socket;
                self->events = events;
                if (self->closeInsideConnect) events->closed(socket, 1006, "refused", false);

                return self->acceptConnect;
            }

            static bool send(void *user, void *, const uint8_t *, size_t, bool) {
                ++static_cast<FakeSocketServer *>(user)->sends;

                return true;
            }

            static void close(void *user, void *, int32_t, const char *) {
                ++static_cast<FakeSocketServer *>(user)->closes;
            }

            creact_websocket_sink sink() {
                creact_websocket_sink s{};
                s.struct_size = sizeof(s);
                s.user = this;
                s.connect = &connect;
                s.send = &send;
                s.close = &close;

                return s;
            }
        };

        struct SocketEvents {
            std::vector<WebSocketEvent> received;

            std::function<void(WebSocketEvent)> collect() {
                return [this](WebSocketEvent event) { received.push_back(std::move(event)); };
            }
        };

        struct FakeClipboard {
            const char *text = nullptr;
            bool ok = false;

            static void read(void *user, creact_clipboard_done_fn done, void *request) {
                auto *self = static_cast<FakeClipboard *>(user);
                done(request, self->text, self->ok);
            }
        };

        struct ClipboardAnswer {
            bool called = false;
            bool hadText = false;
            bool ok = false;
        };

        void readClipboard(FakeClipboard &fake, ClipboardAnswer &answer) {
            const ClipboardSink sink = cClipboardSink(nullptr, &FakeClipboard::read, &fake);
            sink.read([&answer](const char *utf8, bool ok) {
                answer.called = true;
                answer.hadText = utf8 != nullptr;
                answer.ok = ok;
            });
        }
    }

    TEST_CASE("c web adapters: without a connect function the websocket sink is empty") {
        FakeSocketServer server;
        creact_websocket_sink sink = server.sink();
        sink.connect = nullptr;

        CHECK_FALSE(cWebSocketSink(sink).connect);
    }

    TEST_CASE("c web adapters: the websocket protocols go over as one Sec-WebSocket-Protocol value") {
        FakeSocketServer server;
        SocketEvents events;
        const WebSocketSink sink = cWebSocketSink(server.sink());

        REQUIRE(sink.connect(1, "wss://x", {"chat", "v2"}, events.collect()));
        CHECK(server.protocolHeader == "chat,v2");
    }

    TEST_CASE("c web adapters: a websocket connect that closes and then fails is reported") {
        FakeSocketServer server;
        server.closeInsideConnect = true;
        server.acceptConnect = false;
        SocketEvents events;
        const WebSocketSink sink = cWebSocketSink(server.sink());

        CHECK_FALSE(sink.connect(1, "wss://x", {}, events.collect()));
        REQUIRE(events.received.size() == 1);
        CHECK(events.received[0].type == WebSocketEvent::Type::Close);
        CHECK(events.received[0].reason == "refused");
        CHECK_FALSE(sink.send(1, {}, false));
    }

    TEST_CASE("c web adapters: websocket send and close are ignored once the socket closed") {
        FakeSocketServer server;
        SocketEvents events;
        const WebSocketSink sink = cWebSocketSink(server.sink());
        const uint8_t bytes[] = {1, 2};

        REQUIRE(sink.connect(1, "wss://x", {"chat", "v2"}, events.collect()));
        server.events->opened(server.socket, "chat", "");
        CHECK(sink.send(1, bytes, true));

        server.events->closed(server.socket, 1000, "bye", true);
        server.events->message(server.socket, bytes, sizeof(bytes), true);

        CHECK_FALSE(sink.send(1, bytes, true));
        sink.close(1, 1000, "again");

        CHECK(server.sends == 1);
        CHECK(server.closes == 0);
        REQUIRE(events.received.size() == 2);
        CHECK(events.received[0].type == WebSocketEvent::Type::Open);
        CHECK(events.received[1].type == WebSocketEvent::Type::Close);
    }

    TEST_CASE("c web adapters: the clipboard sink passes failed, empty and filled reads through") {
        FakeClipboard refused;
        ClipboardAnswer refusedAnswer;
        readClipboard(refused, refusedAnswer);

        CHECK(refusedAnswer.called);
        CHECK_FALSE(refusedAnswer.ok);

        FakeClipboard empty;
        empty.ok = true;
        ClipboardAnswer emptyAnswer;
        readClipboard(empty, emptyAnswer);

        CHECK(emptyAnswer.called);
        CHECK_FALSE(emptyAnswer.hadText);
        CHECK(emptyAnswer.ok);

        FakeClipboard filled;
        filled.text = "copied";
        filled.ok = true;
        ClipboardAnswer filledAnswer;
        readClipboard(filled, filledAnswer);

        CHECK(filledAnswer.hadText);
        CHECK(filledAnswer.ok);
    }

    TEST_CASE("c web adapters: an exception from the clipboard read callback stays out of the C caller") {
        FakeClipboard filled;
        filled.text = "copied";
        filled.ok = true;
        const ClipboardSink sink = cClipboardSink(nullptr, &FakeClipboard::read, &filled);

        CHECK_NOTHROW(sink.read([](const char *, bool) { throw std::runtime_error("reader failed"); }));
    }
}
