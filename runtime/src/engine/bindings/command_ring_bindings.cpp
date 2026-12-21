#include "engine/bindings/command_ring_bindings.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/bindings/bindings.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <cstdlib>
#include <cstring>
#include <span>
#include <string>

namespace creact {
    namespace {
        size_t ringDataCapacity(const CommandRingState &ring) {
            return ring.bytes - ring::kDataBase;
        }

        JSValue flushFailedAt(JSContext *ctx, size_t failedAt) {
            return JS_NewInt32(ctx, -1 - int32_t(failedAt));
        }

        JSValue rejectOversizedFlush(JSContext *ctx, CommandRingState &ring, uint32_t byteLen) {
            const std::string why = "flush length " + std::to_string(byteLen) + " exceeds the ring capacity " +
                                    std::to_string(ringDataCapacity(ring));
            ring.decoder.rejectFrame(why, 0, byteLen, nullptr);

            return flushFailedAt(ctx, 0);
        }

        JSValue jsFlush(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || !impl->ring.storage) return JS_NewInt32(ctx, 0);

            CommandRingState &ring = impl->ring;
            const uint32_t byteLen = argc >= 1 ? js::toU32(ctx, argv[0]) : 0;
            if (byteLen == 0) return JS_NewInt32(ctx, 0);

            if (byteLen > ringDataCapacity(ring)) return rejectOversizedFlush(ctx, ring, byteLen);

            if (ring.flushes == 0) {
                CREACT_LOG_INFO("command ring: first flush (%u bytes), the bundle is on the binary path", byteLen);
            }

            ring.flushes++;
            CREACT_BENCH_STAGE(Wire);
            ring.decoder.setDriver(impl->opts.driver);
            ring::DecodeStats stats;
            if (!ring.decoder.decode(std::span(ring.storage.get() + ring::kDataBase, byteLen), &stats)) {
                return flushFailedAt(ctx, stats.failedAt);
            }

            return JS_NewInt32(ctx, int32_t(stats.commands));
        }

        JSValue jsPutUtf8(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || !impl->ring.storage || argc < 2) return JS_NewInt32(ctx, -1);

            const uint32_t at = js::toU32(ctx, argv[0]);
            js::BorrowedString text(ctx, argv[1]);
            const size_t padded = (text.size() + 3u) & ~size_t(3);
            if (size_t(at) + padded > impl->ring.bytes) return JS_NewInt32(ctx, -1);

            uint8_t *dst = impl->ring.storage.get() + at;
            std::memcpy(dst, text.data(), text.size());
            std::memset(dst + text.size(), 0, padded - text.size());

            return JS_NewInt32(ctx, int32_t(text.size()));
        }

        JSValue jsRingStats(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            auto *impl = runtimeImpl(ctx);
            JSValue obj = JS_NewObject(ctx);
            if (!impl) return obj;

            const CommandRingState &ring = impl->ring;
            JS_SetPropertyStr(ctx, obj, "zeroCopy", JS_NewBool(ctx, ring.zeroCopyVerified));
            JS_SetPropertyStr(ctx, obj, "flushes", JS_NewFloat64(ctx, double(ring.flushes)));
            JS_SetPropertyStr(ctx, obj, "bytesDrained", JS_NewFloat64(ctx, double(ring.decoder.bytesDrained())));

            return obj;
        }

        bool ringDisabledByEnvironment() {
            const char *off = std::getenv("CREACT_DISABLE_COMMAND_RING");

            return off && off[0] != '\0' && off[0] != '0';
        }

        bool ringDisabledAtBuildTime() {
#if defined(CREACT_ENABLE_COMMAND_RING) && CREACT_ENABLE_COMMAND_RING == 0
            return true;
#else
            return false;
#endif
        }

        void allocateRing(CommandRingState &ring) {
            ring.bytes = size_t(ring::kDataBase) + ring::kDefaultCapacity;
            ring.storage = std::make_unique<uint8_t[]>(ring.bytes);
            const uint32_t header[4] = {ring::kMagic, ring::kWireVersion, ring::kDataBase, ring::vocabVersion()};
            static_assert(sizeof(header) == ring::kHeaderBytes);
            std::memcpy(ring.storage.get(), header, sizeof(header));
        }

        JSValue shareRingWithJs(JSContext *ctx, CommandRingState &ring) {
            JSValue buffer = JS_NewArrayBuffer(ctx, ring.storage.get(), ring.bytes, nullptr, nullptr, true);
            if (JS_IsException(buffer)) {
                CREACT_LOG_ERROR("command ring: JS_NewArrayBuffer failed (%s), falling back to the JSON path",
                                 js::formatException(ctx).c_str());

                return JS_UNDEFINED;
            }

            size_t size = 0;
            const uint8_t *data = JS_GetArrayBuffer(ctx, &size, buffer);
            ring.zeroCopyVerified = data == ring.storage.get() && size == ring.bytes;
            if (ring.zeroCopyVerified) return buffer;

            CREACT_LOG_ERROR("command ring: ArrayBuffer is NOT zero-copy (ptr %p vs %p, size %zu vs %zu); "
                             "disabling the ring",
                             static_cast<const void *>(data), static_cast<const void *>(ring.storage.get()), size,
                             ring.bytes);
            JS_FreeValue(ctx, buffer);

            return JS_UNDEFINED;
        }

        void publishRingSurface(JSContext *ctx, JSValueConst ns, JSValue buffer) {
            namespace surface = ring::surface;
            JS_SetPropertyStr(ctx, ns, surface::kRing, buffer);
            JS_SetPropertyStr(ctx, ns, surface::kDataBase, JS_NewUint32(ctx, ring::kDataBase));
            JS_SetPropertyStr(ctx, ns, surface::kCapacity, JS_NewUint32(ctx, ring::kDefaultCapacity));
            JS_SetPropertyStr(ctx, ns, surface::kWireVersion, JS_NewUint32(ctx, ring::kWireVersion));
            JS_SetPropertyStr(ctx, ns, surface::kVocabVersion, JS_NewUint32(ctx, ring::vocabVersion()));
            bindings::defineFunction<jsFlush>(ctx, ns, surface::kFlush, 1);
            bindings::defineFunction<jsPutUtf8>(ctx, ns, surface::kPutUtf8, 2);
            bindings::defineFunction<jsRingStats>(ctx, ns, surface::kStats, 0);
        }

        bool bundleForcesJson(JSRuntime::Impl &impl) {
            JSValue flag = JS_GetPropertyStr(impl.ctx, impl.global, "__cr_force_json");
            const bool forced = JS_IsBool(flag) && JS_ToBool(impl.ctx, flag) > 0;
            JS_FreeValue(impl.ctx, flag);

            return forced;
        }
    }

    void installCommandRingBindings(JSRuntime::Impl &impl) {
        if (ringDisabledAtBuildTime()) {
            CREACT_LOG_INFO("command ring: disabled at build time");

            return;
        }

        if (ringDisabledByEnvironment()) {
            CREACT_LOG_INFO(
                "command ring: disabled by CREACT_DISABLE_COMMAND_RING, so the bundle will use the JSON path");

            return;
        }

        allocateRing(impl.ring);
        JSValue buffer = shareRingWithJs(impl.ctx, impl.ring);
        if (JS_IsUndefined(buffer)) {
            releaseCommandRing(impl.ring);

            return;
        }

        CREACT_LOG_INFO("command ring: %u-byte zero-copy buffer installed (wire v%u, vocab v%u)",
                        ring::kDefaultCapacity, ring::kWireVersion, ring::vocabVersion());
        publishRingSurface(impl.ctx, impl.engineNs, buffer);
    }

    void noteJsonProps(JSRuntime::Impl &impl, size_t propsBytes) {
        CommandRingState &ring = impl.ring;
        if (propsBytes == 0 || !ring.storage || ring.flushes > 0 || ring.jsonPathChecked) return;

        ring.jsonPathChecked = true;
        if (bundleForcesJson(impl)) return;

        CREACT_LOG_WARN("command ring: installed (wire v%u, vocab v%u) but the bundle sends props on the JSON path. "
                        "Its creact runtime probably expects a different ring surface or version",
                        ring::kWireVersion, ring::vocabVersion());
    }

    void releaseCommandRing(CommandRingState &ring) {
        ring.storage.reset();
        ring.bytes = 0;
        ring.zeroCopyVerified = false;
        ring.flushes = 0;
        ring.jsonPathChecked = false;
        ring.decoder = ring::Decoder();
    }
}
