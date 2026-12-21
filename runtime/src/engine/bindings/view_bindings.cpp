#include "engine/bindings/bindings.h"

#include "diagnostics/log.h"
#include "engine/bindings/binding_support.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/primitive_driver.h"
#include "engine/runtime_impl.h"

#include <limits>
#include <string>
#include <utility>

namespace creact {
    namespace {
        float optionalArg(JSContext *ctx, int argc, JSValueConst *argv, int i, float fallback) {
            if (i >= argc || JS_IsUndefined(argv[i]) || JS_IsNull(argv[i])) return fallback;

            return float(js::toF64(ctx, argv[i]));
        }

        template<void (IPrimitiveDriver::*Scroll)(uint32_t, float, float), bool Relative>
        JSValue jsScroll(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2)) {
                const float fallback = Relative ? 0.0f : std::numeric_limits<float>::quiet_NaN();
                (driver->*Scroll)(js::toU32(ctx, argv[0]), optionalArg(ctx, argc, argv, 2, fallback),
                                  optionalArg(ctx, argc, argv, 1, fallback));
            }

            return JS_UNDEFINED;
        }

        template<bool Capture>
        JSValue jsPointerCapture(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2);
            if (!driver) return JS_FALSE;

            return JS_NewBool(ctx,
                              driver->setPointerCapture(js::toU32(ctx, argv[0]), js::toU32(ctx, argv[1]), Capture));
        }

        template<float (IPrimitiveDriver::*Measure)(uint32_t)>
        JSValue jsMeasure(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1);
            const float value = driver ? (driver->*Measure)(js::toU32(ctx, argv[0])) : 0.0f;

            return JS_NewFloat64(ctx, double(value));
        }

        JSValue jsSetFocus(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1)) driver->setFocus(js::toU32(ctx, argv[0]));

            return JS_UNDEFINED;
        }

        JSValue jsSetLayoutListener(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl) return JS_UNDEFINED;

            JSValue next = argc >= 1 && JS_IsFunction(ctx, argv[0]) ? JS_DupValue(ctx, argv[0]) : JS_UNDEFINED;
            JS_FreeValue(ctx, std::exchange(impl->layoutListener, next));

            return JS_UNDEFINED;
        }

        JSValue jsRequestLayoutNotify(JSContext *ctx, JSValueConst, int, JSValueConst *) {
            if (auto *impl = runtimeImpl(ctx)) impl->layoutNotifyRequested = true;

            return JS_UNDEFINED;
        }

        JSValue jsEvalScript(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (argc < 1) return JS_FALSE;

            const js::BorrowedString source(ctx, argv[0]);
            const std::string filename = argc >= 2 ? js::toStdString(ctx, argv[1]) : "<eval>";
            JSValue result = JS_Eval(ctx, source.data(), source.size(), filename.c_str(), JS_EVAL_TYPE_GLOBAL);
            if (JS_IsException(result)) {
                CREACT_LOG_WARN("evalScript failed (%s): %s", filename.c_str(), js::formatException(ctx).c_str());

                return JS_FALSE;
            }

            JS_FreeValue(ctx, result);

            return JS_TRUE;
        }
    }

    void installViewBindings(JSRuntime::Impl &impl) {
        JSContext *ctx = impl.ctx;
        JSValueConst ns = impl.nativeNs;
        bindings::defineFunction<jsScroll<&IPrimitiveDriver::scrollBy, true>>(ctx, ns, "scrollBy", 3);
        bindings::defineFunction<jsScroll<&IPrimitiveDriver::scrollTo, false>>(ctx, ns, "scrollTo", 3);
        bindings::defineFunction<jsScroll<&IPrimitiveDriver::smoothScrollTo, false>>(ctx, ns, "smoothScrollTo", 3);
        bindings::defineFunction<jsPointerCapture<true>>(ctx, ns, "setPointerCapture", 2);
        bindings::defineFunction<jsPointerCapture<false>>(ctx, ns, "releasePointerCapture", 2);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getScrollX>>(ctx, ns, "getScrollX", 1);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getScrollY>>(ctx, ns, "getScrollY", 1);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getContentWidth>>(ctx, ns, "getContentWidth", 1);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getContentHeight>>(ctx, ns, "getContentHeight", 1);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getViewportWidth>>(ctx, ns, "getViewportWidth", 1);
        bindings::defineFunction<jsMeasure<&IPrimitiveDriver::getViewportHeight>>(ctx, ns, "getViewportHeight", 1);
        bindings::defineFunction<jsSetFocus>(ctx, ns, "setFocus", 1);
        bindings::defineFunction<jsEvalScript>(ctx, ns, "evalScript", 2);
        bindings::defineFunction<jsSetLayoutListener>(ctx, ns, "setLayoutListener", 1);
        bindings::defineFunction<jsRequestLayoutNotify>(ctx, ns, "requestLayoutNotify", 0);
    }
}
