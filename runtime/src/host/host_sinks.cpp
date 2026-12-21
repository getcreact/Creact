#include "creact/creact.hpp"

#include "host/api_guard.h"
#include "host/host_impl.h"

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace creact {
    namespace {
        ClipboardSink clipboardSink(std::function<bool(std::string_view)> write,
                                    std::function<void(Host::ClipboardReadDone)> read) {
            ClipboardSink sink;
            if (write) sink.write = [write = std::move(write)](const char *utf8) { return write(utf8 ? utf8 : ""); };

            if (read) {
                sink.read = [read = std::move(read)](ClipboardReadDone done) {
                    read([done = std::move(done)](std::optional<std::string> text) {
                        done(text ? text->c_str() : nullptr, text.has_value());
                    });
                };
            }

            return sink;
        }
    }

    void Host::setCursorSink(std::function<void(creact_cursor)> sink) {
        if (handle_) guarded(handle_, "Host::setCursorSink", [&] { handle_->setCursorSink(std::move(sink)); });
    }

    void Host::setTextInputSink(std::function<void(bool, float, float, float, float, float)> sink) {
        if (handle_) guarded(handle_, "Host::setTextInputSink", [&] { handle_->setTextInputSink(std::move(sink)); });
    }

    void Host::setClipboard(std::function<bool(std::string_view)> write, std::function<void(ClipboardReadDone)> read) {
        if (!handle_) return;

        guarded(handle_, "Host::setClipboard",
                [&] { handle_->setClipboard(clipboardSink(std::move(write), std::move(read))); });
    }

    void Host::setPrimarySelection(std::function<bool(std::string_view)> write,
                                   std::function<void(ClipboardReadDone)> read) {
        if (!handle_) return;

        guarded(handle_, "Host::setPrimarySelection",
                [&] { handle_->setPrimarySelection(clipboardSink(std::move(write), std::move(read))); });
    }

    void Host::setOpenUrl(std::function<bool(const std::string &)> sink) {
        if (handle_) guarded(handle_, "Host::setOpenUrl", [&] { handle_->webPlatform().setOpenUrl(std::move(sink)); });
    }

    void Host::setRandom(std::function<bool(std::span<uint8_t>)> sink) {
        if (handle_) guarded(handle_, "Host::setRandom", [&] { handle_->webPlatform().setRandom(std::move(sink)); });
    }

    void Host::setHttp(std::function<void(uint64_t, HttpRequest, HttpDone)> fetch,
                       std::function<void(uint64_t)> cancel) {
        if (!handle_) return;

        guarded(handle_, "Host::setHttp",
                [&] { handle_->webPlatform().setHttp({std::move(fetch), std::move(cancel)}); });
    }

    void Host::setWebSocket(WebSocketSink sink) {
        if (!handle_) return;

        guarded(handle_, "Host::setWebSocket", [&] {
            if (!sink.connect) sink = {};

            handle_->webPlatform().setWebSocket(std::move(sink));
        });
    }

    void Host::setWake(std::function<void()> wake) {
        if (handle_) guarded(handle_, "Host::setWake", [&] { handle_->webPlatform().setWake(std::move(wake)); });
    }

    void Host::setTimeZoneOffset(std::function<std::optional<int32_t>(double)> minutesEast) {
        if (!handle_) return;

        guarded(handle_, "Host::setTimeZoneOffset",
                [&] { handle_->webPlatform().setTimeZoneOffset(std::move(minutesEast)); });
    }
}
