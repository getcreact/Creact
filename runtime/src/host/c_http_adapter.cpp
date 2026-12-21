#include "host/c_web_adapters.h"

#include "host/c_boundary.h"
#include "host/c_handles.h"

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        struct CHttpRequest {
            Host::HttpDone done;
        };

        CHandles<CHttpRequest> &httpRequests() {
            static CHandles<CHttpRequest> requests;

            return requests;
        }

        std::vector<HttpHeader> headersFrom(const creact_http_header *headers, size_t count) {
            std::vector<HttpHeader> out;
            if (!headers) return out;

            out.reserve(count);
            for (size_t i = 0; i < count; ++i) out.push_back({orEmpty(headers[i].name), orEmpty(headers[i].value)});

            return out;
        }

        HttpResponse responseFrom(const creact_http_response *in) {
            if (!in) return {.error = "the HTTP client answered with no response"};

            std::string error;
            const std::optional<creact_http_response> r = copyVersionedStruct(in, "creact_http_response", &error);
            if (!r) return {.error = error};

            HttpResponse out;
            out.status = r->status;
            out.statusText = orEmpty(r->status_text);
            out.url = orEmpty(r->url);
            out.headers = headersFrom(r->headers, r->header_count);
            if (r->body && r->body_len) out.body.assign(r->body, r->body + r->body_len);

            out.redirected = r->redirected;
            out.error = orEmpty(r->error);
            if (out.status == 0 && out.error.empty()) out.error = "network error";

            return out;
        }

        void completeCHttp(void *request, const creact_http_response *response) {
            dropExceptions("an HTTP completion", [&] {
                const std::shared_ptr<CHttpRequest> pending = httpRequests().close(request);
                if (pending && pending->done) pending->done(responseFrom(response));
            });
        }

        std::vector<creact_http_header> cHeaders(const std::vector<HttpHeader> &headers) {
            std::vector<creact_http_header> out;
            out.reserve(headers.size());
            for (const HttpHeader &h: headers) out.push_back({h.name.c_str(), h.value.c_str()});

            return out;
        }

        creact_http_request cRequest(const HttpRequest &request, std::span<const creact_http_header> headers) {
            creact_http_request req{};
            req.struct_size = sizeof(req);
            req.method = request.method.c_str();
            req.url = request.url.c_str();
            req.headers = headers.empty() ? nullptr : headers.data();
            req.header_count = headers.size();
            req.body = request.body.empty() ? nullptr : request.body.data();
            req.body_len = request.body.size();
            req.redirect = request.redirect;
            req.timeout_ms = request.timeoutMs;

            return req;
        }

        class CHttpClient {
        public:
            CHttpClient(creact_http_fn fn, creact_http_cancel_fn cancel, void *user)
                : fn_(fn), cancel_(cancel), user_(user) {}

            void fetch(uint64_t id, HttpRequest request, Host::HttpDone done) {
                void *handle = inFlight_.open(id, std::make_shared<CHttpRequest>(CHttpRequest{std::move(done)}));
                const std::vector<creact_http_header> headers = cHeaders(request.headers);
                const creact_http_request req = cRequest(request, headers);
                fn_(user_, &req, &completeCHttp, handle);
            }

            void cancel(uint64_t id) {
                void *handle = inFlight_.take(id);
                if (handle && httpRequests().close(handle) && cancel_) cancel_(user_, handle);
            }

        private:
            creact_http_fn fn_;
            creact_http_cancel_fn cancel_;
            void *user_;
            OpenHandles<CHttpRequest> inFlight_{httpRequests()};
        };
    }

    HttpSink cHttpSink(creact_http_fn fn, creact_http_cancel_fn cancel, void *user) {
        if (!fn) return {};

        auto client = std::make_shared<CHttpClient>(fn, cancel, user);

        HttpSink sink;
        sink.fetch = [client](uint64_t id, HttpRequest request, Host::HttpDone done) {
            client->fetch(id, std::move(request), std::move(done));
        };
        sink.cancel = [client](uint64_t id) { client->cancel(id); };

        return sink;
    }
}
