#include "host/host_web_platform.h"

#include "core/ascii.h"
#include "diagnostics/log.h"
#include "engine/bindings/time_zone_hook.h"
#include "host/host_input.h"

#include <algorithm>
#include <array>
#include <utility>

#if defined(CREACT_BACKEND_SDL3GPU)
#include <SDL3/SDL.h>
#endif

namespace creact {
    namespace {
        constexpr std::array<std::string_view, 3> kBrowserSchemes = {"http", "https", "mailto"};

        std::string_view schemeOf(std::string_view url) {
            const size_t colon = url.find(':');

            return colon == std::string_view::npos ? std::string_view() : url.substr(0, colon);
        }

        bool isBrowserScheme(std::string_view scheme) {
            return std::ranges::any_of(kBrowserSchemes,
                                       [scheme](std::string_view known) { return asciiIEquals(scheme, known); });
        }

        thread_local const HostWebPlatform *t_wakingPlatform = nullptr;

        class WakingScope {
        public:
            explicit WakingScope(const HostWebPlatform *platform)
                : previous_(std::exchange(t_wakingPlatform, platform)) {}

            ~WakingScope() { t_wakingPlatform = previous_; }

            WakingScope(const WakingScope &) = delete;

            WakingScope &operator=(const WakingScope &) = delete;

        private:
            const HostWebPlatform *previous_;
        };
    }

    bool opensInBrowser(std::string_view url) {
        return isBrowserScheme(schemeOf(url));
    }

    HostWebPlatform::HostWebPlatform(const Host::CreateInfo &info, const HostInput &input)
        : info_(info), input_(input) {
#if defined(CREACT_BACKEND_SDL3GPU)
        openUrl_ = [](const std::string &url) { return opensInBrowser(url) && SDL_OpenURL(url.c_str()); };
#endif
    }

    void HostWebPlatform::setHttp(HttpSink sink) {
        http_.fetch = std::move(sink.fetch);
        http_.cancel = http_.fetch ? std::move(sink.cancel) : nullptr;
    }

    std::string HostWebPlatform::storageDir() const {
        return info_.storageDir;
    }

    bool HostWebPlatform::randomBytes(std::span<uint8_t> out) {
        return random_ && random_(out);
    }

    bool HostWebPlatform::openUrl(const std::string &url) {
        return openUrl_ && openUrl_(url);
    }

    bool HostWebPlatform::clipboardWrite(const std::string &utf8) {
        const ClipboardSink &clipboard = input_.clipboard();

        return clipboard.write && clipboard.write(utf8.c_str());
    }

    bool HostWebPlatform::clipboardRead(std::function<void(std::optional<std::string> text)> done) {
        const ClipboardSink &clipboard = input_.clipboard();
        if (!clipboard.read) return false;

        clipboard.read([done = std::move(done)](const char *utf8, bool ok) {
            done(ok && utf8 ? std::optional<std::string>(utf8) : std::nullopt);
        });

        return true;
    }

    void HostWebPlatform::httpFetch(uint64_t id, HttpRequest request, std::function<void(HttpResponse)> done) {
        if (!http_.fetch) {
            IWebPlatform::httpFetch(id, std::move(request), std::move(done));

            return;
        }

        const HttpFetchSink fetch = http_.fetch;
        fetch(id, std::move(request), std::move(done));
    }

    void HostWebPlatform::httpCancel(uint64_t id) {
        if (http_.cancel) http_.cancel(id);
    }

    bool HostWebPlatform::webSocketConnect(uint64_t id, const std::string &url,
                                           const std::vector<std::string> &protocols,
                                           std::function<void(WebSocketEvent)> onEvent) {
        if (!webSocket_.connect) return false;

        const auto connect = webSocket_.connect;

        return connect(id, url, protocols, std::move(onEvent));
    }

    bool HostWebPlatform::webSocketSend(uint64_t id, std::span<const uint8_t> data, bool binary) {
        return webSocket_.send && webSocket_.send(id, data, binary);
    }

    void HostWebPlatform::webSocketClose(uint64_t id, int32_t code, const std::string &reason) {
        if (webSocket_.close) webSocket_.close(id, code, reason);
    }

    void HostWebPlatform::setTimeZoneOffset(std::function<std::optional<int32_t>(double utcMs)> minutesEast) {
        if (minutesEast && !timeZoneHookAvailable()) {
            diag::warnOnce("time-zone-hook-missing",
                           "this creact was built without its QuickJS time zone patch, so "
                           "the time zone offset sink is ignored and dates use the OS time zone");
        }

        timeZoneOffset_ = std::move(minutesEast);
    }

    std::optional<int32_t> HostWebPlatform::timeZoneOffsetMinutesEast(double utcMs) {
        if (!timeZoneOffset_) return std::nullopt;

        return timeZoneOffset_(utcMs);
    }

    void HostWebPlatform::setWake(std::function<void()> wake) {
        std::lock_guard<std::mutex> lock(wakeMutex_);
        wake_ = std::move(wake);
    }

    void HostWebPlatform::wake() {
        if (t_wakingPlatform == this) return;

        std::lock_guard<std::mutex> lock(wakeMutex_);
        const WakingScope waking(this);
        if (wake_) wake_();
    }
}
