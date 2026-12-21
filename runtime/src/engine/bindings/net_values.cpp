#include "engine/bindings/net_values.h"

#include "diagnostics/log.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"

namespace creact::net {
    namespace {
        Bytes copyArrayBuffer(JSContext *ctx, JSValueConst value, std::vector<uint8_t> &out) {
            size_t len = 0;
            const uint8_t *data = JS_GetArrayBuffer(ctx, &len, value);
            if (!data && JS_HasException(ctx)) return Bytes::Threw;

            if (data && len) out.assign(data, data + len);

            return Bytes::Copied;
        }

        Bytes copyTypedArray(JSContext *ctx, JSValueConst value, std::vector<uint8_t> &out) {
            size_t offset = 0;
            size_t len = 0;
            size_t perElement = 0;
            JSValue buffer = JS_GetTypedArrayBuffer(ctx, value, &offset, &len, &perElement);
            if (JS_IsException(buffer)) return Bytes::Threw;

            size_t total = 0;
            const uint8_t *data = JS_GetArrayBuffer(ctx, &total, buffer);
            if (data && len && offset + len <= total) out.assign(data + offset, data + offset + len);

            JS_FreeValue(ctx, buffer);

            return !data && JS_HasException(ctx) ? Bytes::Threw : Bytes::Copied;
        }
    }

    Bytes bytesOf(JSContext *ctx, JSValueConst value, std::vector<uint8_t> &out) {
        if (JS_IsArrayBuffer(value)) return copyArrayBuffer(ctx, value, out);

        if (JS_GetTypedArrayType(value) < 0) return Bytes::NotBytes;

        return copyTypedArray(ctx, value, out);
    }

    std::optional<std::vector<std::string>> readStringArray(JSContext *ctx, JSValueConst array) {
        std::vector<std::string> out;
        if (!JS_IsArray(array)) return out;

        int64_t len = 0;
        if (JS_GetLength(ctx, array, &len) < 0) return std::nullopt;

        for (int64_t i = 0; i < len; ++i) {
            JSValue v = JS_GetPropertyUint32(ctx, array, uint32_t(i));
            if (JS_IsException(v)) return std::nullopt;

            out.push_back(js::toStdString(ctx, v));
            JS_FreeValue(ctx, v);
        }

        return out;
    }

    JSValue newArrayBuffer(JSContext *ctx, std::span<const uint8_t> bytes) {
        static constexpr uint8_t kEmpty = 0;

        return JS_NewArrayBufferCopy(ctx, bytes.empty() ? &kEmpty : bytes.data(), bytes.size());
    }

    JSValue newString(JSContext *ctx, std::string_view text) {
        return JS_NewStringLen(ctx, text.data(), text.size());
    }

    JSValue newId(JSContext *ctx, uint64_t id) {
        return JS_NewFloat64(ctx, double(id));
    }

    uint64_t idArg(JSContext *ctx, JSValueConst value) {
        const int64_t id = js::toI64(ctx, value);

        return id > 0 ? uint64_t(id) : 0;
    }

    void callAndFree(JSContext *ctx, JSValue fn, JSValue arg, const char *what) {
        JSValueConst args[1] = {arg};
        JS_FreeValue(ctx, js::callReportingErrors(ctx, fn, 1, args, what));
        JS_FreeValue(ctx, arg);
        JS_FreeValue(ctx, fn);
    }

    void reportCancelFailure(const char *what) {
        CREACT_LOG_WARN("%s threw while the runtime shut down", what);
    }
}
