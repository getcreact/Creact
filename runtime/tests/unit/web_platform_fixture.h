#ifndef CREACT_TESTS_UNIT_WEB_PLATFORM_FIXTURE_H
#define CREACT_TESTS_UNIT_WEB_PLATFORM_FIXTURE_H

#include <doctest/doctest.h>

#include "engine_test_support.h"

#include "engine/bindings/web_platform.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace creact::test {
    class FakeWebPlatform final : public creact::IWebPlatform {
    public:
        std::string dir;
        bool provideRandom = false;
        int randomCalls = 0;

        std::mutex mu;
        std::map<uint64_t, creact::HttpRequest> requests;
        std::map<uint64_t, std::function<void(creact::HttpResponse)>> httpDone;
        std::vector<uint64_t> cancelled;
        std::map<uint64_t, std::function<void(creact::WebSocketEvent)>> socketEvents;
        std::map<uint64_t, std::string> socketUrls;
        std::vector<std::string> socketProtocols;
        std::vector<std::pair<uint64_t, std::string>> sent;
        std::vector<std::pair<uint64_t, int32_t>> closed;
        std::function<void(std::optional<std::string>)> clipboardDone;
        std::atomic<int> wakes{0};

        std::string storageDir() const override { return dir; }

        void wake() override { ++wakes; }

        bool randomBytes(std::span<uint8_t> out) override {
            ++randomCalls;
            if (!provideRandom) return false;

            std::ranges::fill(out, uint8_t(0x5A));

            return true;
        }

        bool clipboardRead(std::function<void(std::optional<std::string>)> done) override {
            clipboardDone = std::move(done);

            return true;
        }

        bool httpAvailable() const override { return true; }

        void httpFetch(uint64_t id, creact::HttpRequest request,
                       std::function<void(creact::HttpResponse)> done) override {
            std::lock_guard<std::mutex> lock(mu);
            requests[id] = std::move(request);
            httpDone[id] = std::move(done);
        }

        void httpCancel(uint64_t id) override {
            std::lock_guard<std::mutex> lock(mu);
            cancelled.push_back(id);
        }

        bool webSocketAvailable() const override { return true; }

        bool webSocketConnect(uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                              std::function<void(creact::WebSocketEvent)> onEvent) override {
            std::lock_guard<std::mutex> lock(mu);
            if (url.find("refuse") != std::string::npos) return false;

            socketEvents[id] = std::move(onEvent);
            socketUrls[id] = url;
            socketProtocols = protocols;

            return true;
        }

        bool webSocketSend(uint64_t id, std::span<const uint8_t> data, bool binary) override {
            std::lock_guard<std::mutex> lock(mu);
            sent.emplace_back(id, (binary ? "bin:" : "text:") + std::string(data.begin(), data.end()));

            return true;
        }

        void webSocketClose(uint64_t id, int32_t code, const std::string &) override {
            std::lock_guard<std::mutex> lock(mu);
            closed.emplace_back(id, code);
        }

        std::function<void(creact::HttpResponse)> takeDone(uint64_t id) {
            std::lock_guard<std::mutex> lock(mu);
            auto done = std::move(httpDone[id]);
            httpDone.erase(id);

            return done;
        }

        std::function<void(creact::WebSocketEvent)> socket(uint64_t id) {
            std::lock_guard<std::mutex> lock(mu);

            return socketEvents[id];
        }
    };

    struct WebFixture {
        RecordingDriver driver;
        creact::JSRuntime rt;

        explicit WebFixture(creact::IWebPlatform *platform) : rt(options(&driver, platform)) {
            std::string err;
            REQUIRE_MESSAGE(rt.init(&err), err);
        }

        static creact::JSRuntime::Options options(RecordingDriver *d, creact::IWebPlatform *p) {
            creact::JSRuntime::Options o;
            o.driver = d;
            o.platform = p;

            return o;
        }

        bool eval(const std::string &source, std::string *error = nullptr) {
            std::string ignored;

            return rt.evalBundle(source, "<test>", error ? error : &ignored);
        }

        bool holds(const std::string &expression) {
            std::string err;
            const bool ok = eval("if (!(" + expression + ")) throw new Error('expected: ' + " +
                                     EngineFixture::quoted(expression) + ");",
                                 &err);
            if (!ok) MESSAGE(err);

            return ok;
        }
    };

    inline uint64_t idOf(WebFixture &f, const char *expression) {
        f.driver.calls.clear();
        f.eval(std::string("__cr_engine.createPrimitive(String(") + expression + "), '{}');");
        if (f.driver.calls.size() != 1) return 0;

        return std::stoull(f.driver.calls[0].substr(std::string("create ").size()));
    }

    inline creact::HttpResponse response(int32_t status, const std::string &body) {
        creact::HttpResponse r;
        r.status = status;
        r.statusText = status == 201 ? "Created" : "OK";
        r.url = "https://x.test/final";
        r.headers = {{"Content-Type", "text/plain"}, {"X-B", "2"}};
        r.body.assign(body.begin(), body.end());
        r.redirected = true;

        return r;
    }

    inline void answerFromThread(std::function<void(creact::HttpResponse)> done, creact::HttpResponse r) {
        std::thread worker([&] { done(std::move(r)); });
        worker.join();
    }

    inline constexpr const char *kFetch =
        "globalThis.got = null;"
        "globalThis.id = __cr_platform.httpFetch({method: 'POST', url: 'https://x.test/a',"
        " headers: ['X-A', '1', 'Accept', 'text/plain'], body: new Uint8Array([1, 2, 3]).buffer,"
        " redirect: 'manual', timeoutMs: 500}, function (r) { globalThis.got = r; });";
}

#endif
