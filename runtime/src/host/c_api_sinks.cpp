#include "creact/creact.h"

#include "host/api_guard.h"
#include "host/c_boundary.h"
#include "host/c_web_adapters.h"
#include "host/host_impl.h"
#include "text_edit/input_hints.h"

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>

using creact::guarded;

namespace {
    using creact::text_edit::AutoCapitalize;
    using creact::text_edit::EnterKeyHint;
    using creact::text_edit::InputMode;

    static_assert(int(InputMode::Text) == CREACT_INPUT_MODE_TEXT);
    static_assert(int(InputMode::None) == CREACT_INPUT_MODE_NONE);
    static_assert(int(InputMode::Decimal) == CREACT_INPUT_MODE_DECIMAL);
    static_assert(int(InputMode::Numeric) == CREACT_INPUT_MODE_NUMERIC);
    static_assert(int(InputMode::Tel) == CREACT_INPUT_MODE_TEL);
    static_assert(int(InputMode::Search) == CREACT_INPUT_MODE_SEARCH);
    static_assert(int(InputMode::Email) == CREACT_INPUT_MODE_EMAIL);
    static_assert(int(InputMode::Url) == CREACT_INPUT_MODE_URL);
    static_assert(int(EnterKeyHint::Default) == CREACT_ENTER_KEY_DEFAULT);
    static_assert(int(EnterKeyHint::Enter) == CREACT_ENTER_KEY_ENTER);
    static_assert(int(EnterKeyHint::Done) == CREACT_ENTER_KEY_DONE);
    static_assert(int(EnterKeyHint::Go) == CREACT_ENTER_KEY_GO);
    static_assert(int(EnterKeyHint::Next) == CREACT_ENTER_KEY_NEXT);
    static_assert(int(EnterKeyHint::Previous) == CREACT_ENTER_KEY_PREVIOUS);
    static_assert(int(EnterKeyHint::Search) == CREACT_ENTER_KEY_SEARCH);
    static_assert(int(EnterKeyHint::Send) == CREACT_ENTER_KEY_SEND);
    static_assert(int(AutoCapitalize::None) == CREACT_AUTOCAPITALIZE_NONE);
    static_assert(int(AutoCapitalize::Sentences) == CREACT_AUTOCAPITALIZE_SENTENCES);
    static_assert(int(AutoCapitalize::Words) == CREACT_AUTOCAPITALIZE_WORDS);
    static_assert(int(AutoCapitalize::Characters) == CREACT_AUTOCAPITALIZE_CHARACTERS);

    std::function<bool(std::span<uint8_t>)> randomSink(creact_random_fn fn, void *user) {
        if (!fn) return {};

        return [fn, user](std::span<uint8_t> out) { return fn(user, out.data(), out.size()); };
    }

    std::function<std::optional<int32_t>(double)> timeZoneSink(creact_time_zone_offset_fn fn, void *user) {
        if (!fn) return {};

        return [fn, user](double utcMs) -> std::optional<int32_t> {
            int32_t minutesEast = 0;
            if (!fn(user, utcMs, &minutesEast)) return std::nullopt;

            return minutesEast;
        };
    }
}

extern "C" {
void creact_host_set_cursor_sink(creact_host *host, creact_cursor_fn fn, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_cursor_sink", [&] {
        if (!fn) {
            host->setCursorSink({});

            return;
        }

        host->setCursorSink([fn, user](creact_cursor shape) { fn(user, shape); });
    });
}

void creact_host_set_text_input_sink(creact_host *host, creact_text_input_fn fn, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_text_input_sink", [&] {
        if (!fn) {
            host->setTextInputSink({});

            return;
        }

        host->setTextInputSink([fn, user](bool active, float x, float y, float w, float h, float caretOffsetX) {
            fn(user, active, x, y, w, h, caretOffsetX);
        });
    });
}

bool creact_host_get_text_input_hints(const creact_host *host, creact_text_input_hints *out) {
    const creact::text_edit::InputHints defaults;
    const creact::TextInputArea *area = host ? &host->textInputArea() : nullptr;
    const creact::text_edit::InputHints &h = area && area->active ? area->hints : defaults;
    creact_text_input_hints full{};
    full.input_mode = int32_t(h.mode);
    full.enter_key_hint = int32_t(h.enterKey);
    full.autocapitalize = int32_t(h.capitalize);
    full.autocorrect = h.autocorrect;
    full.multiline = h.multiline;
    full.secure = h.secure;

    return creact::writeVersionedStruct(full, out) && area && area->active;
}

void creact_host_set_clipboard(creact_host *host, creact_clipboard_write_fn write, creact_clipboard_read_fn read,
                               void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_clipboard", [&] { host->setClipboard(creact::cClipboardSink(write, read, user)); });
}

void creact_host_set_primary_selection(creact_host *host, creact_clipboard_write_fn write,
                                       creact_clipboard_read_fn read, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_primary_selection",
            [&] { host->setPrimarySelection(creact::cClipboardSink(write, read, user)); });
}

void creact_host_set_open_url(creact_host *host, creact_open_url_fn fn, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_open_url", [&] {
        std::function<bool(const std::string &)> sink;
        if (fn) sink = [fn, user](const std::string &url) { return fn(user, url.c_str()); };

        host->webPlatform().setOpenUrl(std::move(sink));
    });
}

void creact_host_set_random(creact_host *host, creact_random_fn fn, void *user) {
    if (host) guarded(host, "creact_host_set_random", [&] { host->webPlatform().setRandom(randomSink(fn, user)); });
}

void creact_host_set_http(creact_host *host, creact_http_fn fn, creact_http_cancel_fn cancel, void *user) {
    if (host)
        guarded(host, "creact_host_set_http",
                [&] { host->webPlatform().setHttp(creact::cHttpSink(fn, cancel, user)); });
}

void creact_host_set_websocket(creact_host *host, const creact_websocket_sink *sink) {
    if (!host) return;

    guarded(host, "creact_host_set_websocket", [&] {
        if (!sink) {
            host->webPlatform().setWebSocket({});

            return;
        }

        std::string error;
        const auto copy = creact::copyVersionedStruct(sink, "creact_websocket_sink", &error);
        if (!copy) {
            host->recordFailure("creact_host_set_websocket: " + error);

            return;
        }

        host->webPlatform().setWebSocket(creact::cWebSocketSink(*copy));
    });
}

void creact_host_set_wake(creact_host *host, creact_wake_fn fn, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_wake", [&] {
        std::function<void()> wake;
        if (fn) wake = [fn, user] { fn(user); };

        host->webPlatform().setWake(std::move(wake));
    });
}

void creact_host_set_time_zone_offset(creact_host *host, creact_time_zone_offset_fn fn, void *user) {
    if (!host) return;

    guarded(host, "creact_host_set_time_zone_offset",
            [&] { host->webPlatform().setTimeZoneOffset(timeZoneSink(fn, user)); });
}
}
