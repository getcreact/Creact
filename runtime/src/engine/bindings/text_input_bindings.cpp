#include "engine/bindings/bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/js_values.h"
#include "engine/primitive_driver.h"
#include "engine/runtime_impl.h"
#include "text_edit/text_boundaries.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>

namespace creact {
    namespace {
        PrimitiveNode *textInputFor(JSContext *ctx, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1);
            PrimitiveNode *node = driver ? driver->nodeForHandle(js::toU32(ctx, argv[0])) : nullptr;

            return node && node->type == PrimitiveType::TextInput ? node : nullptr;
        }

        int utf16Offset(JSContext *ctx, JSValueConst value) {
            const int64_t units = js::toI64(ctx, value);

            return int(std::clamp<int64_t>(units, 0, std::numeric_limits<int>::max()));
        }

        void selectBytes(PrimitiveNode &node, size_t start, size_t end, bool backward) {
            if (end < start) std::swap(start, end);

            const size_t anchor = backward ? end : start;
            const size_t focus = backward ? start : end;
            if (node.input().edit.anchor == anchor && node.input().edit.focus == focus) return;

            TextEditState &edit = node.editInput().edit;
            edit.anchor = anchor;
            edit.focus = focus;
            edit.preferredX.reset();
            ++edit.revision;
            node.dirtyPaint = true;
        }

        JSValue jsGetTextValue(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            const PrimitiveNode *node = textInputFor(ctx, argc, argv);
            if (!node) return JS_NULL;

            const std::string &value = node->paint.textValue;

            return JS_NewStringLen(ctx, value.data(), value.size());
        }

        JSValue jsGetTextSelection(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            const PrimitiveNode *node = textInputFor(ctx, argc, argv);
            if (!node) return JS_NULL;

            const std::string &value = node->paint.textValue;
            const TextEditState &edit = node->input().edit;
            const size_t start = std::min(edit.selectionStart(), value.size());
            const size_t end = std::min(edit.selectionEnd(), value.size());
            JSValue out = JS_NewObject(ctx);
            JS_SetPropertyStr(ctx, out, "start", JS_NewInt32(ctx, text_edit::utf16Units(value, start)));
            JS_SetPropertyStr(ctx, out, "end", JS_NewInt32(ctx, text_edit::utf16Units(value, end)));
            JS_SetPropertyStr(ctx, out, "backward", JS_NewBool(ctx, edit.focus < edit.anchor));

            return out;
        }

        JSValue jsSetTextSelection(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            PrimitiveNode *node = argc >= 3 ? textInputFor(ctx, argc, argv) : nullptr;
            if (!node) return JS_UNDEFINED;

            const std::string &value = node->paint.textValue;
            const size_t start = text_edit::byteForUtf16(value, utf16Offset(ctx, argv[1]));
            const size_t end = text_edit::byteForUtf16(value, utf16Offset(ctx, argv[2]));
            const bool backward = argc >= 4 && JS_ToBool(ctx, argv[3]) == 1;
            selectBytes(*node, start, end, backward);

            return JS_UNDEFINED;
        }
    }

    void installTextInputBindings(JSRuntime::Impl &impl) {
        JSContext *ctx = impl.ctx;
        JSValueConst ns = impl.nativeNs;
        bindings::defineFunction<jsGetTextValue>(ctx, ns, "getTextValue", 1);
        bindings::defineFunction<jsGetTextSelection>(ctx, ns, "getTextSelection", 1);
        bindings::defineFunction<jsSetTextSelection>(ctx, ns, "setTextSelection", 4);
    }
}
