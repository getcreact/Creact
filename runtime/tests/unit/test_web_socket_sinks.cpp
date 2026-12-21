#include <doctest/doctest.h>

#include "string_search.h"
#include "web_sink_fixture.h"

#include <string>
#include <thread>
#include <vector>

namespace creact::test {
    namespace {
        struct SocketProbe {
            std::string url;
            std::string protocols;
            void *socket = nullptr;
            const creact_websocket_events *events = nullptr;
            std::vector<std::string> sent;
            int32_t closeCode = 0;
        };

        bool onSocketConnect(void *user, void *socket, const char *url, const char *protocols,
                             const creact_websocket_events *events) {
            auto *p = static_cast<SocketProbe *>(user);
            p->url = url;
            p->protocols = protocols;
            p->socket = socket;
            p->events = events;

            return true;
        }

        bool onSocketSend(void *user, void *, const uint8_t *data, size_t len, bool binary) {
            static_cast<SocketProbe *>(user)->sent.push_back((binary ? "bin:" : "text:") +
                                                             std::string(reinterpret_cast<const char *>(data), len));

            return true;
        }

        void onSocketClose(void *user, void *, int32_t code, const char *) {
            static_cast<SocketProbe *>(user)->closeCode = code;
        }
    }

    TEST_CASE("web socket sink: a WebSocket sink with a short struct_size is refused, a full one carries open, message, send and close") {
        EvalHost js;
        HostGuard guard(js.info());
        REQUIRE(creact_host_ok(guard.host));

        SocketProbe probe;
        creact_websocket_sink sink{};
        sink.struct_size = 4;
        sink.user = &probe;
        sink.connect = &onSocketConnect;
        creact_host_set_websocket(guard.host, &sink);
        CHECK(contains(creact_host_last_error(guard.host), "creact_websocket_sink.struct_size is 4"));
        CHECK(js.eval(guard.host, "__cr_platform.webSocketAvailable()") == "false");

        sink.struct_size = sizeof(sink);
        sink.send = &onSocketSend;
        sink.close = &onSocketClose;
        creact_host_set_websocket(guard.host, &sink);
        CHECK(js.eval(guard.host, "__cr_platform.webSocketAvailable()") == "true");
        js.eval(guard.host,
                "globalThis.ws = __cr_platform.webSocketConnect('wss://chat.test/', ['chat', 'v2'], function (e) {"
                "  __cr_native.dispatch(e.type + ':' + (e.type === 'message' ? e.data : e.type === 'close'"
                "   ? e.code + ',' + e.reason + ',' + e.wasClean : e.protocol)); })");
        CHECK(probe.url == "wss://chat.test/");
        CHECK(probe.protocols == "chat,v2");
        REQUIRE(probe.events != nullptr);
        CHECK(probe.events->struct_size == sizeof(creact_websocket_events));

        std::thread worker([&] {
            probe.events->opened(probe.socket, "chat", nullptr);
            const char *hello = "hello";
            probe.events->message(probe.socket, reinterpret_cast<const uint8_t *>(hello), 5, false);
        });
        worker.join();
        js.dispatched.clear();
        settle(guard.host);
        REQUIRE(js.dispatched.size() == 2);
        CHECK(js.dispatched[0] == "open:chat");
        CHECK(js.dispatched[1] == "message:hello");

        CHECK(js.eval(guard.host, "__cr_platform.webSocketSend(ws, 'hi')") == "true");
        CHECK(probe.sent == std::vector<std::string>{"text:hi"});
        js.eval(guard.host, "__cr_platform.webSocketClose(ws, 4000, 'done')");
        CHECK(probe.closeCode == 4000);
        probe.events->closed(probe.socket, 4000, "done", true);
        js.dispatched.clear();
        settle(guard.host);
        CHECK(js.last() == "close:4000,done,true");
        CHECK(js.eval(guard.host, "__cr_platform.webSocketSend(ws, 'gone')") == "false");

        creact_host_set_websocket(guard.host, nullptr);
        CHECK(js.eval(guard.host, "__cr_platform.webSocketAvailable()") == "false");
    }

    TEST_CASE("web socket sink: a socket still open when the host goes away gets 1001, and late events are safe") {
        EvalHost js;
        SocketProbe probe;
        creact_websocket_sink sink{};
        sink.struct_size = sizeof(sink);
        sink.user = &probe;
        sink.connect = &onSocketConnect;
        sink.close = &onSocketClose;
        {
            HostGuard guard(js.info());
            creact_host_set_websocket(guard.host, &sink);
            js.eval(guard.host, "__cr_platform.webSocketConnect('wss://a.test', [], function () {})");
            REQUIRE(probe.socket != nullptr);
        }

        CHECK(probe.closeCode == 1001);
        std::thread worker([&] { probe.events->closed(probe.socket, 1001, nullptr, true); });
        worker.join();
    }
}
