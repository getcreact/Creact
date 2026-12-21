#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "web_platform_fixture.h"

#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace creact::test {
    TEST_CASE("web websocket: open, messages and close arrive in order, send needs an open socket") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        REQUIRE(f.eval("globalThis.log = [];"
                       "globalThis.ws = __cr_platform.webSocketConnect('wss://a.test/chat', ['chat', 'v2'],"
                       " function (e) {"
                       "  if (e.type === 'open') log.push('open:' + e.protocol);"
                       "  if (e.type === 'message') log.push(typeof e.data === 'string' ? 'text:' + e.data"
                       "    : 'bin:' + new Uint8Array(e.data).join(','));"
                       "  if (e.type === 'close') log.push('close:' + e.code + ':' + e.reason + ':' + e.wasClean);"
                       " });"));
        const uint64_t id = idOf(f, "globalThis.ws");
        REQUIRE(id > 0);
        CHECK(platform.socketUrls[id] == "wss://a.test/chat");
        CHECK(platform.socketProtocols == std::vector<std::string>{"chat", "v2"});
        CHECK(f.holds("__cr_platform.webSocketSend(ws, 'early') === false"));

        std::function<void(WebSocketEvent)> emit = platform.socket(id);
        std::thread worker([&] {
            WebSocketEvent open;
            open.type = WebSocketEvent::Type::Open;
            open.protocol = "chat";
            emit(open);
            WebSocketEvent text;
            text.type = WebSocketEvent::Type::Message;
            text.data = {'h', 'e', 'y'};
            emit(text);
            WebSocketEvent bin;
            bin.type = WebSocketEvent::Type::Message;
            bin.binary = true;
            bin.data = {1, 2};
            emit(bin);
        });
        worker.join();
        f.rt.tick();
        CHECK(f.holds("log.join(' ') === 'open:chat text:hey bin:1,2'"));
        CHECK(f.holds("__cr_platform.webSocketSend(ws, 'yo') === true"));
        CHECK(f.holds("__cr_platform.webSocketSend(ws, new Uint8Array([65, 66]).buffer) === true"));
        REQUIRE(platform.sent.size() == 2);
        CHECK(platform.sent[0].second == "text:yo");
        CHECK(platform.sent[1].second == "bin:AB");

        CHECK(f.eval("__cr_platform.webSocketClose(ws, 1000, 'bye');"));
        REQUIRE(platform.closed.size() == 1);
        CHECK(platform.closed[0] == std::make_pair(id, 1000));

        WebSocketEvent close;
        close.type = WebSocketEvent::Type::Close;
        close.code = 1000;
        close.reason = "bye";
        close.wasClean = true;
        emit(close);
        WebSocketEvent stray;
        stray.type = WebSocketEvent::Type::Message;
        emit(stray);
        f.rt.tick();
        CHECK(f.holds("log.join(' ') === 'open:chat text:hey bin:1,2 close:1000:bye:true'"));
        CHECK(f.holds("__cr_platform.webSocketSend(ws, 'after') === false"));
        CHECK(f.holds("__cr_platform.webSocketConnect('wss://refuse.test', [], function () {}) === 0"));
    }

    TEST_CASE("web clipboard: a read answered inside the call still arrives on the tick") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        REQUIRE(f.eval("globalThis.clip = 'unset';"
                       "globalThis.started = __cr_platform.clipboardReadText(function (t) { clip = t; });"));
        CHECK(f.holds("started === true"));
        REQUIRE(platform.clipboardDone);
        platform.clipboardDone("pasted");
        CHECK(f.holds("clip === 'unset'"));
        f.rt.tick();
        CHECK(f.holds("clip === 'pasted'"));

        REQUIRE(f.eval("__cr_platform.clipboardReadText(function (t) { clip = t; });"));
        platform.clipboardDone(std::nullopt);
        f.rt.tick();
        CHECK(f.holds("clip === null"));
    }

    TEST_CASE("web release: shutting down with requests and sockets in flight is clean") {
        TempDir temp("web_release");
        FakeWebPlatform platform;
        platform.dir = temp.path().string();
        std::function<void(HttpResponse)> lateDone;
        std::function<void(WebSocketEvent)> lateEvent;
        uint64_t httpId = 0;
        uint64_t socketId = 0;
        {
            WebFixture f(&platform);
            REQUIRE(f.eval(kFetch));
            REQUIRE(f.eval("globalThis.ws = __cr_platform.webSocketConnect('wss://a.test', [], function () {});"));
            REQUIRE(f.eval("__cr_platform.clipboardReadText(function () {});"));
            REQUIRE(f.eval("__cr_platform.storageSave('{\"bye\":\"1\"}');"));
            httpId = idOf(f, "globalThis.id");
            socketId = idOf(f, "globalThis.ws");
            lateDone = platform.takeDone(httpId);
            lateEvent = platform.socket(socketId);
            f.rt.shutdown();
            REQUIRE(platform.cancelled.size() == 1);
            CHECK(platform.cancelled[0] == httpId);
            REQUIRE(platform.closed.size() == 1);
            CHECK(platform.closed[0] == std::make_pair(socketId, 1001));
            CHECK(readFile((temp / "localStorage.json").string()) == "{\"bye\":\"1\"}");
        }

        std::thread worker([&] {
            lateDone(response(200, "late"));
            WebSocketEvent close;
            lateEvent(close);
            platform.clipboardDone("late");
        });
        worker.join();
    }
}
