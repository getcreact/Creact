#ifndef CREACT_ENGINE_BINDINGS_NET_VALUES_H
#define CREACT_ENGINE_BINDINGS_NET_VALUES_H

#include <quickjs.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact::net {
    enum class Bytes { Copied, NotBytes, Threw };

    Bytes bytesOf(JSContext *ctx, JSValueConst value, std::vector<uint8_t> &out);

    std::optional<std::vector<std::string>> readStringArray(JSContext *ctx, JSValueConst array);

    JSValue newArrayBuffer(JSContext *ctx, std::span<const uint8_t> bytes);

    JSValue newString(JSContext *ctx, std::string_view text);

    JSValue newId(JSContext *ctx, uint64_t id);

    uint64_t idArg(JSContext *ctx, JSValueConst value);

    void callAndFree(JSContext *ctx, JSValue fn, JSValue arg, const char *what);

    void reportCancelFailure(const char *what);

    void cancelReportingErrors(const char *what, auto cancel) {
        try {
            cancel();
        } catch (...) {
            reportCancelFailure(what);
        }
    }
}

#endif
