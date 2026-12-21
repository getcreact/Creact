#include <doctest/doctest.h>

#include "string_search.h"
#include "web_sink_fixture.h"

#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace creact::test {
    namespace {
        struct HttpProbe {
            std::mutex mu;
            std::string method;
            std::string url;
            std::vector<std::string> headers;
            std::string body;
            int32_t redirect = -1;
            uint32_t requestSize = 0;
            std::vector<void *> tokens;
            std::vector<void *> cancelled;
            creact_http_done_fn done = nullptr;
        };

        void onHttp(void *user, const creact_http_request *req, creact_http_done_fn done, void *request) {
            auto *p = static_cast<HttpProbe *>(user);
            std::lock_guard<std::mutex> lock(p->mu);
            p->requestSize = req->struct_size;
            p->method = req->method;
            p->url = req->url;
            p->headers.clear();
            for (size_t i = 0; i < req->header_count; ++i) {
                p->headers.push_back(std::string(req->headers[i].name) + "=" + req->headers[i].value);
            }

            p->body.assign(reinterpret_cast<const char *>(req->body), req->body ? req->body_len : 0);
            p->redirect = req->redirect;
            p->tokens.push_back(request);
            p->done = done;
        }

        void onHttpCancel(void *user, void *request) {
            static_cast<HttpProbe *>(user)->cancelled.push_back(request);
        }

        void answerHttp(HttpProbe &probe, void *token, int32_t status, const char *body, uint32_t structSize = 0) {
            std::thread worker([&] {
                const creact_http_header headers[] = {{"Content-Type", "text/plain"}};
                creact_http_response r{};
                r.struct_size = structSize ? structSize : sizeof(r);
                r.status = status;
                r.status_text = "OK";
                r.headers = headers;
                r.header_count = 1;
                r.body = reinterpret_cast<const uint8_t *>(body);
                r.body_len = std::strlen(body);
                probe.done(token, &r);
            });
            worker.join();
        }

        const char *kFetchJs =
            "__cr_platform.httpFetch({method: 'PUT', url: 'https://api.test/x', headers: ['Accept', 'text/plain'],"
            " body: new Uint8Array([104, 105]).buffer, redirect: 'error', timeoutMs: 0}, function (r) {"
            "  __cr_native.dispatch('done ' + r.status + ' ' + r.error + ' '"
            "   + String.fromCharCode.apply(null, new Uint8Array(r.body)) + ' ' + r.headers.join('|')); })";
    }

    TEST_CASE("web http sink: an HTTP answer from another thread arrives, a cancelled one does not, a short struct is an error and one after destroy is safe") {
        EvalHost js;
        HttpProbe probe;
        HostGuard guard(js.info());
        REQUIRE(creact_host_ok(guard.host));
        CHECK(js.eval(guard.host, "__cr_platform.httpAvailable()") == "false");

        creact_host_set_http(guard.host, &onHttp, &onHttpCancel, &probe);
        CHECK(js.eval(guard.host, "__cr_platform.httpAvailable()") == "true");
        js.eval(guard.host, kFetchJs);
        REQUIRE(probe.tokens.size() == 1);
        CHECK(probe.requestSize == sizeof(creact_http_request));
        CHECK(probe.method == "PUT");
        CHECK(probe.url == "https://api.test/x");
        CHECK(probe.headers == std::vector<std::string>{"Accept=text/plain"});
        CHECK(probe.body == "hi");
        CHECK(probe.redirect == CREACT_HTTP_REDIRECT_ERROR);

        answerHttp(probe, probe.tokens[0], 200, "ok");
        CHECK(creact_host_next_deadline(guard.host) == 0.0f);
        js.dispatched.clear();
        settle(guard.host);
        CHECK(js.last() == "done 200  ok Content-Type|text/plain");

        js.eval(guard.host, "globalThis.pending = " + std::string(kFetchJs));
        REQUIRE(probe.tokens.size() == 2);
        js.eval(guard.host, "__cr_platform.httpCancel(pending)");
        REQUIRE(probe.cancelled.size() == 1);
        CHECK(probe.cancelled[0] == probe.tokens[1]);
        answerHttp(probe, probe.tokens[1], 200, "late");
        js.dispatched.clear();
        settle(guard.host);
        CHECK(js.dispatched.empty());

        js.eval(guard.host, kFetchJs);
        REQUIRE(probe.tokens.size() == 3);
        answerHttp(probe, probe.tokens[2], 200, "old", 8);
        js.dispatched.clear();
        settle(guard.host);
        CHECK(contains(js.last(), "done 0 creact_http_response.struct_size is 8"));

        js.eval(guard.host, kFetchJs);
        REQUIRE(probe.tokens.size() == 4);
        creact_host_destroy(guard.host);
        guard.host = nullptr;
        answerHttp(probe, probe.tokens[3], 200, "after destroy");
    }

    TEST_CASE("web http sink: removing the HTTP sink still delivers the answer to a request in flight") {
        EvalHost js;
        HttpProbe probe;
        HostGuard guard(js.info());
        creact_host_set_http(guard.host, &onHttp, &onHttpCancel, &probe);
        js.eval(guard.host, kFetchJs);
        REQUIRE(probe.tokens.size() == 1);
        creact_host_set_http(guard.host, nullptr, nullptr, nullptr);
        CHECK(js.eval(guard.host, "__cr_platform.httpAvailable()") == "false");
        answerHttp(probe, probe.tokens[0], 200, "still delivered");
        js.dispatched.clear();
        settle(guard.host);
        CHECK(js.last() == "done 200  still delivered Content-Type|text/plain");
    }
}
