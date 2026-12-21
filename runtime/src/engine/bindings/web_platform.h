#ifndef CREACT_ENGINE_BINDINGS_WEB_PLATFORM_H
#define CREACT_ENGINE_BINDINGS_WEB_PLATFORM_H

#include "creact/creact.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace creact {
    class IWebPlatform {
    public:
        virtual ~IWebPlatform() = default;

        virtual std::string storageDir() const { return {}; }

        virtual bool randomBytes(std::span<uint8_t> out) { return false; }

        virtual bool openUrl(const std::string &url) { return false; }

        virtual bool clipboardWrite(const std::string &utf8) { return false; }

        virtual bool clipboardRead(std::function<void(std::optional<std::string> text)> done) { return false; }

        virtual bool httpAvailable() const { return false; }

        virtual void httpFetch(uint64_t id, HttpRequest request, std::function<void(HttpResponse)> done) {
            done(HttpResponse{.error = "no HTTP sink"});
        }

        virtual void httpCancel(uint64_t id) {}

        virtual bool webSocketAvailable() const { return false; }

        virtual bool webSocketConnect(uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                                      std::function<void(WebSocketEvent)> onEvent) {
            return false;
        }

        virtual bool webSocketSend(uint64_t id, std::span<const uint8_t> data, bool binary) { return false; }

        virtual void webSocketClose(uint64_t id, int32_t code, const std::string &reason) {}

        virtual std::optional<int32_t> timeZoneOffsetMinutesEast(double utcMs) { return std::nullopt; }

        virtual void wake() {}
    };
}

#endif
