#ifndef CREACT_ENGINE_JS_VALUES_H
#define CREACT_ENGINE_JS_VALUES_H

#include <quickjs.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace creact::js {
    void clearPendingException(JSContext *ctx);

    std::string describe(JSContext *ctx, JSValueConst value);

    std::string describeWithStack(JSContext *ctx, JSValueConst value);

    std::string toStdString(JSContext *ctx, JSValueConst value);

    uint32_t toU32(JSContext *ctx, JSValueConst value);

    int64_t toI64(JSContext *ctx, JSValueConst value);

    double toF64(JSContext *ctx, JSValueConst value);

    class BorrowedString {
    public:
        BorrowedString(JSContext *ctx, JSValueConst value);

        ~BorrowedString();

        BorrowedString(const BorrowedString &) = delete;

        BorrowedString &operator=(const BorrowedString &) = delete;

        const char *data() const { return chars_ ? chars_ : ""; }

        size_t size() const { return len_; }

        std::string_view view() const { return {data(), len_}; }

    private:
        JSContext *ctx_;
        const char *chars_ = nullptr;
        size_t len_ = 0;
    };
}

#endif
