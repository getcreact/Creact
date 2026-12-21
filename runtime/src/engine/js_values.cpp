#include "engine/js_values.h"

#include <optional>
#include <string>
#include <utility>

namespace creact::js {
    namespace {
        std::optional<std::string> copyString(JSContext *ctx, JSValueConst value) {
            size_t len = 0;
            const char *chars = JS_ToCStringLen(ctx, &len, value);
            if (!chars) {
                clearPendingException(ctx);

                return std::nullopt;
            }

            std::string out(chars, len);
            JS_FreeCString(ctx, chars);

            return out;
        }

        std::string describeWithStringConstructor(JSContext *ctx, JSValueConst value) {
            JSValue global = JS_GetGlobalObject(ctx);
            JSValue stringCtor = JS_GetPropertyStr(ctx, global, "String");
            JSValueConst args[1] = {value};
            JSValue text = JS_Call(ctx, stringCtor, JS_UNDEFINED, 1, args);
            JS_FreeValue(ctx, stringCtor);
            JS_FreeValue(ctx, global);

            const std::optional<std::string> out = JS_IsException(text) ? std::nullopt : copyString(ctx, text);
            if (JS_IsException(text)) clearPendingException(ctx);
            JS_FreeValue(ctx, text);

            return out.value_or("[unprintable]");
        }

        std::string withoutTrailingNewlines(std::string text) {
            while (!text.empty() && text.back() == '\n') text.pop_back();

            return text;
        }

        std::optional<std::string> stackTrace(JSContext *ctx, JSValueConst error) {
            JSValue stack = JS_GetPropertyStr(ctx, error, "stack");
            std::optional<std::string> text;
            if (JS_IsException(stack)) clearPendingException(ctx);
            else if (JS_IsString(stack)) text = copyString(ctx, stack);
            JS_FreeValue(ctx, stack);

            return text;
        }
    }

    void clearPendingException(JSContext *ctx) {
        JS_FreeValue(ctx, JS_GetException(ctx));
    }

    std::string describe(JSContext *ctx, JSValueConst value) {
        if (std::optional<std::string> text = copyString(ctx, value)) return std::move(*text);

        return describeWithStringConstructor(ctx, value);
    }

    std::string describeWithStack(JSContext *ctx, JSValueConst value) {
        std::string out = describe(ctx, value);
        if (!JS_IsError(value)) return out;

        const std::optional<std::string> stack = stackTrace(ctx, value);
        const std::string trace = stack ? withoutTrailingNewlines(*stack) : std::string();
        if (!trace.empty()) out += "\n" + trace;

        return out;
    }

    std::string toStdString(JSContext *ctx, JSValueConst value) {
        if (JS_IsUndefined(value) || JS_IsNull(value)) return {};

        return copyString(ctx, value).value_or(std::string{});
    }

    uint32_t toU32(JSContext *ctx, JSValueConst value) {
        uint32_t out = 0;
        if (JS_ToUint32(ctx, &out, value) < 0) clearPendingException(ctx);

        return out;
    }

    int64_t toI64(JSContext *ctx, JSValueConst value) {
        int64_t out = 0;
        if (JS_ToInt64(ctx, &out, value) < 0) clearPendingException(ctx);

        return out;
    }

    double toF64(JSContext *ctx, JSValueConst value) {
        double out = 0.0;
        if (JS_ToFloat64(ctx, &out, value) < 0) {
            clearPendingException(ctx);

            return 0.0;
        }

        return out;
    }

    BorrowedString::BorrowedString(JSContext *ctx, JSValueConst value) : ctx_(ctx) {
        if (JS_IsUndefined(value) || JS_IsNull(value)) return;

        chars_ = JS_ToCStringLen(ctx, &len_, value);
        if (!chars_) {
            len_ = 0;
            clearPendingException(ctx);
        }
    }

    BorrowedString::~BorrowedString() {
        if (chars_) JS_FreeCString(ctx_, chars_);
    }
}
