#include "engine/bindings/storage_bindings.h"

#include "core/utf8_path.h"
#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/bindings/storage_writer.h"
#include "engine/bindings/web_state.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <cstdio>
#include <optional>
#include <string>

namespace creact {
    namespace {
        std::string storageDirOf(const IWebPlatform *platform) {
            return platform ? platform->storageDir() : std::string();
        }

        std::string storageDirOf(JSContext *ctx) {
            return storageDirOf(webPlatform(ctx));
        }

        void noteMemoryOnly() {
            diag::warnOnce("localStorage:memory-only",
                           "localStorage has no storage directory (creact_host_create_info::storage_dir), so it "
                           "lives in memory and is lost on exit");
        }

        std::optional<std::string> readFile(const std::string &path) {
            const UniqueFile f = openUtf8File(path, "rb");
            if (!f) return std::nullopt;

            std::string text;
            char buf[16384];
            size_t n = 0;
            while ((n = std::fread(buf, 1, sizeof(buf), f.get())) > 0) text.append(buf, n);

            if (std::ferror(f.get())) return std::nullopt;

            return text;
        }

        bool isSnapshot(JSContext *ctx, const std::string &text) {
            JSValue parsed = JS_ParseJSON(ctx, text.c_str(), text.size(), "<localStorage>");
            const bool ok = !JS_IsException(parsed) && JS_IsObject(parsed) && !JS_IsArray(parsed);
            if (JS_IsException(parsed)) js::clearPendingException(ctx);

            JS_FreeValue(ctx, parsed);

            return ok;
        }

        void loadFromDisk(JSContext *ctx, WebStorage &storage) {
            storage.loaded = true;
            const std::string dir = storageDirOf(ctx);
            if (dir.empty()) {
                noteMemoryOnly();

                return;
            }

            const std::string path = storageFilePath(dir);
            std::optional<std::string> text = readFile(path);
            if (!text) return;

            if (!isSnapshot(ctx, *text)) {
                diag::warnOnce("localStorage:corrupt:" + path, "localStorage: %s is not a JSON object, starting empty",
                               path.c_str());

                return;
            }

            storage.snapshot = std::move(text);
        }

        JSValue jsStorageLoad(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            WebState *web = webState(ctx);
            if (!web) return JS_NULL;

            if (!web->storage.loaded) loadFromDisk(ctx, web->storage);

            const auto &snapshot = web->storage.snapshot;

            return snapshot ? JS_NewStringLen(ctx, snapshot->data(), snapshot->size()) : JS_NULL;
        }

        JSValue jsStorageSave(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            WebState *web = webState(ctx);
            if (!web || argc < 1) return JS_UNDEFINED;

            if (!web->storage.loaded && storageDirOf(ctx).empty()) noteMemoryOnly();

            web->storage.loaded = true;
            web->storage.snapshot = js::toStdString(ctx, argv[0]);
            web->storage.dirty = true;

            return JS_UNDEFINED;
        }

        JSValue jsStoragePersistent(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            return JS_NewBool(ctx, !storageDirOf(ctx).empty());
        }
    }

    void installStorageBindings(JSContext *ctx, JSValueConst platform) {
        bindings::defineFunction<jsStorageLoad>(ctx, platform, "storageLoad", 0);
        bindings::defineFunction<jsStorageSave>(ctx, platform, "storageSave", 1);
        bindings::defineFunction<jsStoragePersistent>(ctx, platform, "storagePersistent", 0);
    }

    void flushStorage(JSRuntime::Impl &impl) {
        if (!impl.web || !impl.web->storage.dirty) return;

        WebStorage &storage = impl.web->storage;
        storage.dirty = false;
        const std::string dir = storageDirOf(impl.opts.platform);
        if (dir.empty() || !storage.snapshot) return;

        storage.writer.submit(dir, *storage.snapshot);
    }
}
