#ifndef CREACT_HOST_HOST_WEB_PLATFORM_H
#define CREACT_HOST_HOST_WEB_PLATFORM_H

#include "creact/creact.hpp"

#include "engine/bindings/web_platform.h"

#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    class HostInput;

    using HttpFetchSink = std::function<void(uint64_t id, HttpRequest request, Host::HttpDone done)>;

    struct HttpSink {
        HttpFetchSink fetch;
        std::function<void(uint64_t id)> cancel;
    };

    bool opensInBrowser(std::string_view url);

    class HostWebPlatform final : public IWebPlatform {
    public:
        HostWebPlatform(const Host::CreateInfo &info, const HostInput &input);

        void setOpenUrl(std::function<bool(const std::string &url)> sink) { openUrl_ = std::move(sink); }

        void setWake(std::function<void()> wake);

        void setRandom(std::function<bool(std::span<uint8_t> out)> sink) { random_ = std::move(sink); }

        void setHttp(HttpSink sink);

        void setWebSocket(WebSocketSink sink) { webSocket_ = std::move(sink); }

        void setTimeZoneOffset(std::function<std::optional<int32_t>(double utcMs)> minutesEast);

        std::string storageDir() const override;

        bool randomBytes(std::span<uint8_t> out) override;

        bool openUrl(const std::string &url) override;

        bool clipboardWrite(const std::string &utf8) override;

        bool clipboardRead(std::function<void(std::optional<std::string> text)> done) override;

        bool httpAvailable() const override { return static_cast<bool>(http_.fetch); }

        void httpFetch(uint64_t id, HttpRequest request, std::function<void(HttpResponse)> done) override;

        void httpCancel(uint64_t id) override;

        bool webSocketAvailable() const override { return static_cast<bool>(webSocket_.connect); }

        bool webSocketConnect(uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                              std::function<void(WebSocketEvent)> onEvent) override;

        bool webSocketSend(uint64_t id, std::span<const uint8_t> data, bool binary) override;

        void webSocketClose(uint64_t id, int32_t code, const std::string &reason) override;

        std::optional<int32_t> timeZoneOffsetMinutesEast(double utcMs) override;

        void wake() override;

    private:
        const Host::CreateInfo &info_;
        const HostInput &input_;
        std::function<bool(const std::string &)> openUrl_;
        std::function<bool(std::span<uint8_t>)> random_;
        HttpSink http_;
        WebSocketSink webSocket_;
        std::function<std::optional<int32_t>(double)> timeZoneOffset_;
        std::mutex wakeMutex_;
        std::function<void()> wake_;
    };
}

#endif
