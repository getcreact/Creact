#include "engine/bindings/clipboard_bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <optional>
#include <string>
#include <utility>

namespace creact {
    namespace {
        JSValue jsClipboardWriteText(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IWebPlatform *platform = webPlatform(ctx);

            return JS_NewBool(ctx, platform && argc >= 1 && platform->clipboardWrite(js::toStdString(ctx, argv[0])));
        }

        bool startClipboardRead(IWebPlatform &platform, const WebState &web, uint64_t id) {
            try {
                return platform.clipboardRead([done = web.completer<ClipboardText>(id)](
                                                  std::optional<std::string> text) { done({std::move(text)}); });
            } catch (...) {
                return false;
            }
        }

        JSValue jsClipboardReadText(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IWebPlatform *platform = webPlatform(ctx);
            WebState *web = webState(ctx);
            if (!platform || !web || argc < 1 || !JS_IsFunction(ctx, argv[0])) return JS_FALSE;

            const uint64_t id = nextWebId();
            web->clipboardReads.add(ctx, id, argv[0]);
            const bool started = startClipboardRead(*platform, *web, id);
            if (!started) JS_FreeValue(ctx, web->clipboardReads.take(id));

            return JS_NewBool(ctx, started);
        }
    }

    void installClipboardBindings(JSContext *ctx, JSValueConst platform) {
        bindings::defineFunction<jsClipboardWriteText>(ctx, platform, "clipboardWriteText", 1);
        bindings::defineFunction<jsClipboardReadText>(ctx, platform, "clipboardReadText", 1);
    }

    void deliverCompletion(JSRuntime::Impl &impl, uint64_t id, const ClipboardText &read) {
        JSContext *ctx = impl.ctx;
        JSValue fn = impl.web->clipboardReads.take(id);
        if (JS_IsUndefined(fn)) return;

        JSValue arg = read.text ? JS_NewStringLen(ctx, read.text->data(), read.text->size()) : JS_NULL;
        JSValueConst args[1] = {arg};
        JS_FreeValue(ctx, js::callReportingErrors(ctx, fn, 1, args, "clipboard read callback"));
        JS_FreeValue(ctx, arg);
        JS_FreeValue(ctx, fn);
    }

    void releaseClipboard(JSRuntime::Impl &impl) {
        impl.web->clipboardReads.releaseAll(impl.ctx);
    }
}
