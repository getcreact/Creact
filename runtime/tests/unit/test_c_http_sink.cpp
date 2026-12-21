#include <doctest/doctest.h>

#include "host/c_web_adapters.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct FakeHttpClient {
            std::optional<creact_http_response> answerInside;
            std::string method;
            std::string url;
            std::vector<std::string> headers;
            std::string body;
            creact_http_done_fn done = nullptr;
            void *request = nullptr;
            int cancels = 0;

            static void fetch(void *user, const creact_http_request *req, creact_http_done_fn done, void *request) {
                auto *self = static_cast<FakeHttpClient *>(user);
                self->method = req->method;
                self->url = req->url;
                for (size_t i = 0; i < req->header_count; ++i) {
                    self->headers.push_back(std::string(req->headers[i].name) + ": " + req->headers[i].value);
                }
                self->body.assign(reinterpret_cast<const char *>(req->body), req->body_len);
                self->done = done;
                self->request = request;
                if (self->answerInside) done(request, &*self->answerInside);
            }

            static void cancel(void *user, void *) { ++static_cast<FakeHttpClient *>(user)->cancels; }

            void answer(const creact_http_response *response) const { done(request, response); }
        };

        creact_http_response okResponse() {
            creact_http_response r{};
            r.struct_size = sizeof(r);
            r.status = 200;
            r.status_text = "OK";

            return r;
        }

        HttpRequest postRequest() {
            HttpRequest request;
            request.method = "POST";
            request.url = "https://example.test/a";
            request.headers = {{"Accept", "text/plain"}};
            request.body = {'h', 'i'};

            return request;
        }

        struct Responses {
            std::vector<HttpResponse> received;

            Host::HttpDone collect() {
                return [this](HttpResponse response) { received.push_back(std::move(response)); };
            }
        };
    }

    TEST_CASE("c http sink: without a fetch function the sink is empty") {
        const HttpSink sink = cHttpSink(nullptr, &FakeHttpClient::cancel, nullptr);

        CHECK_FALSE(sink.fetch);
        CHECK_FALSE(sink.cancel);
    }

    TEST_CASE("c http sink: the request reaches C and an answer given inside the call is accepted") {
        FakeHttpClient client;
        client.answerInside = okResponse();
        Responses responses;
        const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, &FakeHttpClient::cancel, &client);

        sink.fetch(1, postRequest(), responses.collect());

        CHECK(client.method == "POST");
        CHECK(client.url == "https://example.test/a");
        CHECK(client.headers == std::vector<std::string>{"Accept: text/plain"});
        CHECK(client.body == "hi");
        REQUIRE(responses.received.size() == 1);
        CHECK(responses.received[0].status == 200);
        CHECK(responses.received[0].statusText == "OK");
        CHECK(responses.received[0].error.empty());
    }

    TEST_CASE("c http sink: a missing, too small or status 0 response becomes an error") {
        FakeHttpClient client;
        Responses responses;
        const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, nullptr, &client);

        sink.fetch(1, postRequest(), responses.collect());
        client.answer(nullptr);

        creact_http_response tooSmall = okResponse();
        tooSmall.struct_size = 4;
        sink.fetch(2, postRequest(), responses.collect());
        client.answer(&tooSmall);

        creact_http_response noStatus = okResponse();
        noStatus.status = 0;
        sink.fetch(3, postRequest(), responses.collect());
        client.answer(&noStatus);

        REQUIRE(responses.received.size() == 3);
        CHECK(responses.received[0].error == "the HTTP client answered with no response");
        CHECK(responses.received[1].error.find("struct_size") != std::string::npos);
        CHECK(responses.received[2].error == "network error");
    }

    TEST_CASE("c http sink: each request completes once, and a cancel ends it for good") {
        FakeHttpClient client;
        Responses responses;
        const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, &FakeHttpClient::cancel, &client);
        const creact_http_response ok = okResponse();

        sink.fetch(1, postRequest(), responses.collect());
        client.answer(&ok);
        client.answer(&ok);
        sink.cancel(1);

        CHECK(responses.received.size() == 1);
        CHECK(client.cancels == 0);

        sink.fetch(2, postRequest(), responses.collect());
        sink.cancel(2);
        CHECK(client.cancels == 1);

        client.answer(&ok);
        CHECK(responses.received.size() == 1);
        CHECK(client.cancels == 1);
    }

    TEST_CASE("c http sink: a replaced request with the same id stays answerable") {
        FakeHttpClient client;
        Responses responses;
        const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, nullptr, &client);
        const creact_http_response ok = okResponse();

        sink.fetch(7, postRequest(), responses.collect());
        void *first = client.request;
        sink.fetch(7, postRequest(), responses.collect());

        client.done(first, &ok);
        client.answer(&ok);

        CHECK(responses.received.size() == 2);
    }

    TEST_CASE("c http sink: an answer to a request cancelled without a cancel function is ignored") {
        FakeHttpClient client;
        Responses responses;
        const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, nullptr, &client);
        const creact_http_response ok = okResponse();

        sink.fetch(1, postRequest(), responses.collect());
        sink.cancel(1);
        client.answer(&ok);

        CHECK(responses.received.empty());
    }

    TEST_CASE("c http sink: an answer that arrives after the sink is gone is still delivered") {
        FakeHttpClient client;
        Responses responses;
        const creact_http_response ok = okResponse();
        {
            const HttpSink sink = cHttpSink(&FakeHttpClient::fetch, &FakeHttpClient::cancel, &client);
            sink.fetch(1, postRequest(), responses.collect());
        }

        client.answer(&ok);

        CHECK(responses.received.size() == 1);
    }
}
