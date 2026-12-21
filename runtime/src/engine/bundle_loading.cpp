#include "engine/js_runtime.h"

#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"
#include "engine/bytecode_cache.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"


#include <optional>
#include <span>
#include <vector>

namespace creact {
    namespace {
        bool ready(const JSRuntime::Impl &impl, std::string *error) {
            if (impl.initialized) {
                impl.enterFromHost();

                return true;
            }

            if (error) *error = "JSRuntime not initialized";

            return false;
        }

        bool fail(JSContext *ctx, std::string *error, const char *what) {
            const std::string msg = js::formatException(ctx);
            if (error) *error = msg;

            if (what) CREACT_LOG_ERROR("%s: %s", what, msg.c_str());

            return false;
        }

        bool run(JSContext *ctx, JSValue compiled, std::string *error, const char *what) {
            CREACT_BOOT_PHASE("js.bundle.execute");
            JSValue result = JS_EvalFunction(ctx, compiled);
            if (JS_IsException(result)) return fail(ctx, error, what);

            JS_FreeValue(ctx, result);

            return true;
        }

        JSValue compile(JSContext *ctx, std::string_view source, const char *filename) {
            CREACT_BOOT_PHASE("js.bundle.compile");

            return JS_Eval(ctx, source.data(), source.size(), filename ? filename : "<bundle>",
                           JS_EVAL_TYPE_GLOBAL | JS_EVAL_FLAG_COMPILE_ONLY);
        }

        JSValue readBytecode(JSContext *ctx, std::span<const uint8_t> image) {
            CREACT_BOOT_PHASE("js.bytecode.read_object");

            return JS_ReadObject(ctx, image.data(), image.size(), JS_READ_OBJ_BYTECODE);
        }

        bool writeCache(JSContext *ctx, JSValueConst compiled, const std::string &path,
                        const bytecode::CacheHeader &header) {
            CREACT_BOOT_PHASE("js.cache.write");
            size_t len = 0;
            uint8_t *blob = JS_WriteObject(ctx, &len, compiled, JS_WRITE_OBJ_BYTECODE);
            if (!blob) return false;

            const bool ok = bytecode::writeImage(path, header, {blob, len});
            js_free(ctx, blob);

            return ok;
        }

        std::optional<std::vector<uint8_t>> readCache(const std::string &path, const bytecode::CacheHeader &header) {
            CREACT_BOOT_PHASE("js.cache.read");

            return bytecode::readImage(path, &header);
        }
    }

    bool JSRuntime::evalBundle(std::string_view source, const char *filename, std::string *error) {
        if (!ready(*impl_, error)) return false;

        JSContext *ctx = impl_->ctx;
        JSValue result = JS_Eval(ctx, source.data(), source.size(), filename ? filename : "<bundle>",
                                 JS_EVAL_TYPE_GLOBAL);
        if (JS_IsException(result)) return fail(ctx, error, "evalBundle exception");

        JS_FreeValue(ctx, result);

        return true;
    }

    bool JSRuntime::evalBytecode(std::span<const uint8_t> image, std::string *error) {
        if (!ready(*impl_, error)) return false;

        if (image.empty()) {
            if (error) *error = "evalBytecode: empty image";

            return false;
        }

        JSContext *ctx = impl_->ctx;
        JSValue compiled = readBytecode(ctx, image);
        if (JS_IsException(compiled)) return fail(ctx, error, nullptr);

        return run(ctx, compiled, error, "evalBytecode exception");
    }

    bool JSRuntime::evalBytecodeFile(const std::string &path, std::string *error) {
        if (!ready(*impl_, error)) return false;

        std::optional<std::vector<uint8_t>> payload;
        {
            CREACT_BOOT_PHASE("js.bytecode.file_read");
            payload = bytecode::readImage(path, nullptr);
            if (!payload) {
                if (error) *error = "unusable bytecode image: " + path;

                return false;
            }
        }

        return evalBytecode(*payload, error);
    }

    bool JSRuntime::compileToBytecodeFile(std::string_view source, const char *filename, const std::string &outPath,
                                          std::string *error) {
        if (!ready(*impl_, error)) return false;

        JSContext *ctx = impl_->ctx;
        JSValue compiled = compile(ctx, source, filename);
        if (JS_IsException(compiled)) return fail(ctx, error, nullptr);

        const bool ok = writeCache(ctx, compiled, outPath, bytecode::headerFor(source));
        JS_FreeValue(ctx, compiled);
        if (!ok && error) *error = "could not write " + outPath;

        return ok;
    }

    bool JSRuntime::evalBundleCached(std::string_view source, const char *filename, const std::string &cachePath,
                                     std::string *error, BundleLoadPath *loadPath) {
        if (loadPath) *loadPath = BundleLoadPath::Source;

        if (!ready(*impl_, error)) return false;

        if (cachePath.empty()) {
            CREACT_BOOT_PHASE("js.bundle.eval_source");

            return evalBundle(source, filename, error);
        }

        JSContext *ctx = impl_->ctx;
        const bytecode::CacheHeader header = bytecode::headerFor(source);
        if (const std::optional<std::vector<uint8_t>> payload = readCache(cachePath, header)) {
            JSValue cached = readBytecode(ctx, *payload);
            if (!JS_IsException(cached)) {
                if (loadPath) *loadPath = BundleLoadPath::Cache;

                return run(ctx, cached, error, "evalBundleCached exception");
            }

            js::clearPendingException(ctx);
            CREACT_LOG_WARN("bundle bytecode cache rejected by engine, recompiling");
        }

        JSValue compiled = compile(ctx, source, filename);
        if (JS_IsException(compiled)) return fail(ctx, error, "evalBundleCached compile exception");

        if (!writeCache(ctx, compiled, cachePath, header)) {
            CREACT_LOG_WARN("bytecode cache not written: %s", cachePath.c_str());
        }

        return run(ctx, compiled, error, "evalBundleCached exception");
    }
}
