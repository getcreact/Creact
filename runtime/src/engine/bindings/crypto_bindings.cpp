#include "engine/bindings/crypto_bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/bindings/os_random.h"
#include "engine/bindings/web_state.h"

#include <span>

namespace creact {
    namespace {
        constexpr size_t kMaxRandomBytes = 65536;

        bool fillRandomBytes(IWebPlatform *platform, std::span<uint8_t> out) {
            if (out.empty()) return true;

            if (platform && platform->randomBytes(out)) return true;

            return fillFromOsRandom(out);
        }

        JSValue jsGetRandomValues(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (argc < 1) return JS_ThrowTypeError(ctx, "getRandomValues: expected a Uint8Array");

            size_t len = 0;
            uint8_t *data = JS_GetUint8Array(ctx, &len, argv[0]);
            if (!data) return JS_HasException(ctx) ? JS_EXCEPTION : JS_UNDEFINED;

            if (len > kMaxRandomBytes) {
                return JS_ThrowRangeError(ctx, "getRandomValues: %zu bytes asked, at most 65536 per call", len);
            }

            if (!fillRandomBytes(webPlatform(ctx), {data, len})) {
                return JS_ThrowInternalError(ctx, "getRandomValues: no entropy source works");
            }

            return JS_UNDEFINED;
        }
    }

    void installCryptoBindings(JSContext *ctx, JSValueConst platform) {
        bindings::defineFunction<jsGetRandomValues>(ctx, platform, "getRandomValues", 1);
    }
}
