#include "engine/bindings/bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/js_values.h"
#include "engine/primitive_driver.h"
#include "engine/runtime_impl.h"
#include "input/node_coordinates.h"
#include "layout/text_span_geometry.h"

#include <optional>

namespace creact {
    namespace {
        void setNumber(JSContext *ctx, JSValueConst obj, const char *name, float value) {
            JS_SetPropertyStr(ctx, obj, name, JS_NewFloat64(ctx, double(value)));
        }

        JSValue newRect(JSContext *ctx, float x, float y, float w, float h) {
            JSValue rect = JS_NewObject(ctx);
            setNumber(ctx, rect, "x", x);
            setNumber(ctx, rect, "y", y);
            setNumber(ctx, rect, "w", w);
            setNumber(ctx, rect, "h", h);

            return rect;
        }

        JSValue newRect(JSContext *ctx, const IPrimitiveDriver::NodeRect &rect) {
            return newRect(ctx, rect.x, rect.y, rect.w, rect.h);
        }

        JSValue jsGetNodeRect(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1);
            const auto rect = driver ? driver->getNodeRect(js::toU32(ctx, argv[0])) : std::nullopt;
            if (!rect) return JS_NULL;

            return newRect(ctx, *rect);
        }

        JSValue jsGetNodeLayoutBox(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1);
            const auto box = driver ? driver->getNodeLayoutBox(js::toU32(ctx, argv[0])) : std::nullopt;
            if (!box) return JS_NULL;

            JSValue rect = newRect(ctx, box->x, box->y, box->w, box->h);
            static constexpr const char *kBorder[4] = {"bt", "br", "bb", "bl"};
            static constexpr const char *kPadding[4] = {"pt", "pr", "pb", "pl"};
            for (int i = 0; i < 4; ++i) {
                setNumber(ctx, rect, kBorder[i], box->border[i]);
                setNumber(ctx, rect, kPadding[i], box->padding[i]);
            }

            return rect;
        }

        JSValue textSpanClientRects(JSContext *ctx, const PrimitiveNode &node) {
            const Point2D scroll = ancestorScroll(&node);
            JSValue out = JS_NewArray(ctx);
            uint32_t i = 0;
            for (const TextSpanRect &r: textSpanRects(node)) {
                JS_SetPropertyUint32(ctx, out, i++, newRect(ctx, r.x - scroll.x, r.y - scroll.y, r.w, r.h));
            }

            return out;
        }

        JSValue jsGetNodeClientRects(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1);
            if (!driver) return JS_NULL;

            const uint32_t handle = js::toU32(ctx, argv[0]);
            const PrimitiveNode *node = driver->nodeForHandle(handle);
            if (node && node->paint.text.spanOwner) return textSpanClientRects(ctx, *node);

            const auto rect = driver->getNodeRect(handle);
            if (!rect) return JS_NULL;

            JSValue out = JS_NewArray(ctx);
            JS_SetPropertyUint32(ctx, out, 0, newRect(ctx, *rect));

            return out;
        }

        JSValue jsGetWindowState(JSContext *ctx, JSValueConst, int argc, JSValueConst *) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 0);
            const auto window = driver ? driver->getWindowState() : std::nullopt;
            if (!window) return JS_NULL;

            JSValue state = JS_NewObject(ctx);
            JS_SetPropertyStr(ctx, state, "focused", JS_NewBool(ctx, window->focused));
            JS_SetPropertyStr(ctx, state, "hidden", JS_NewBool(ctx, window->hidden));

            return state;
        }

        JSValue jsGetCursorState(JSContext *ctx, JSValueConst, int argc, JSValueConst *) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 0);
            JSValue cursor = JS_NewObject(ctx);
            JS_SetPropertyStr(ctx, cursor, "visible", JS_NewBool(ctx, driver && driver->getCursorVisible()));
            setNumber(ctx, cursor, "x", driver ? driver->getCursorX() : 0.0f);
            setNumber(ctx, cursor, "y", driver ? driver->getCursorY() : 0.0f);
            JS_SetPropertyStr(ctx, cursor, "hovered", JS_NewBool(ctx, driver && driver->getCursorHovered()));

            return cursor;
        }
    }

    void installNodeGeometryBindings(JSRuntime::Impl &impl) {
        JSContext *ctx = impl.ctx;
        JSValueConst ns = impl.nativeNs;
        bindings::defineFunction<jsGetNodeRect>(ctx, ns, "getNodeRect", 1);
        bindings::defineFunction<jsGetNodeClientRects>(ctx, ns, "getNodeClientRects", 1);
        bindings::defineFunction<jsGetNodeLayoutBox>(ctx, ns, "getNodeLayoutBox", 1);
        bindings::defineFunction<jsGetWindowState>(ctx, ns, "getWindowState", 0);
        bindings::defineFunction<jsGetCursorState>(ctx, ns, "getCursorState", 0);
    }
}
