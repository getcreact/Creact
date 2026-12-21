#include <doctest/doctest.h>

#include "web_platform_fixture.h"

#include <cstdint>
#include <limits>
#include <vector>

namespace creact::test {
    TEST_CASE("web http: a response completed on another thread arrives on the next tick") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        CHECK(f.holds("__cr_platform.httpAvailable() === true"));
        REQUIRE(f.eval(kFetch));
        CHECK(f.holds("globalThis.id > 0"));
        const uint64_t id = idOf(f, "globalThis.id");
        REQUIRE(platform.requests.count(id) == 1);

        const HttpRequest &req = platform.requests[id];
        CHECK(req.method == "POST");
        CHECK(req.url == "https://x.test/a");
        REQUIRE(req.headers.size() == 2);
        CHECK(req.headers[0] == HttpHeader{"X-A", "1"});
        CHECK(req.headers[1] == HttpHeader{"Accept", "text/plain"});
        CHECK(req.body == std::vector<uint8_t>{1, 2, 3});
        CHECK(req.redirect == CREACT_HTTP_REDIRECT_MANUAL);
        CHECK(req.timeoutMs == 500);

        answerFromThread(platform.takeDone(id), response(201, "hi"));
        CHECK(f.holds("globalThis.got === null"));
        CHECK(f.rt.nextDeadlineSeconds() == 0.0f);

        f.rt.tick();
        CHECK(f.holds("got.status === 201 && got.statusText === 'Created' && got.redirected === true"));
        CHECK(f.holds("got.url === 'https://x.test/final' && got.error === ''"));
        CHECK(f.holds("got.headers.join('|') === 'Content-Type|text/plain|X-B|2'"));
        CHECK(f.holds(
            "got.body instanceof ArrayBuffer && String.fromCharCode.apply(null, new Uint8Array(got.body)) === 'hi'"));
        CHECK(f.rt.nextDeadlineSeconds() == std::numeric_limits<float>::infinity());
    }

    TEST_CASE("web http: a response completed on another thread wakes the embedder, until shutdown") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        REQUIRE(f.eval(kFetch));
        const uint64_t first = idOf(f, "globalThis.id");
        REQUIRE(f.eval(kFetch));
        const uint64_t second = idOf(f, "globalThis.id");
        CHECK(platform.wakes == 0);

        answerFromThread(platform.takeDone(first), response(200, "a"));
        CHECK(platform.wakes == 1);

        f.rt.shutdown();
        answerFromThread(platform.takeDone(second), response(200, "b"));
        CHECK(platform.wakes == 1);
    }

    TEST_CASE("web http: after httpCancel the callback never runs") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        REQUIRE(f.eval(kFetch));
        const uint64_t id = idOf(f, "globalThis.id");
        CHECK(f.eval("__cr_platform.httpCancel(globalThis.id); __cr_platform.httpCancel(globalThis.id);"));
        REQUIRE(platform.cancelled.size() == 1);
        CHECK(platform.cancelled[0] == id);

        answerFromThread(platform.takeDone(id), response(200, "late"));
        f.rt.tick();
        CHECK(f.holds("globalThis.got === null"));
    }

    TEST_CASE("web http: without a platform fetch answers with a network error") {
        WebFixture f(nullptr);
        REQUIRE(f.eval(kFetch));
        CHECK(f.holds("globalThis.got === null"));
        f.rt.tick();
        CHECK(f.holds("got.status === 0 && got.error === 'no HTTP sink' && got.body.byteLength === 0"));
        CHECK(f.holds("(function () { try { __cr_platform.httpFetch({}, 5); return false; }"
                      " catch (e) { return e instanceof TypeError; } })()"));
    }

    TEST_CASE("web http: a request field that throws or a detached body makes httpFetch throw") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        CHECK(f.holds("(function () { try {"
                      " __cr_platform.httpFetch({get url() { throw new Error('boom'); }}, function () {});"
                      " return false; } catch (e) { return e.message === 'boom'; } })()"));
        CHECK(f.holds("(function () { const body = new ArrayBuffer(4); body.transfer(); try {"
                      " __cr_platform.httpFetch({method: 'POST', url: 'https://x.test', headers: [], body: body},"
                      " function () {}); return false; } catch (e) { return e instanceof TypeError; } })()"));
        CHECK(f.holds("(function () { const headers = ['X-A', '1'];"
                      " Object.defineProperty(headers, 0, {get() { throw new Error('header'); }}); try {"
                      " __cr_platform.httpFetch({url: 'https://x.test', headers: headers}, function () {});"
                      " return false; } catch (e) { return e.message === 'header'; } })()"));
        CHECK(platform.requests.empty());
    }
}
