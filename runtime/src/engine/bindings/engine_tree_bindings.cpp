#include "engine/bindings/bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/bindings/command_ring_bindings.h"
#include "engine/js_values.h"
#include "engine/primitive_driver.h"
#include "engine/runtime_impl.h"

namespace creact {
    namespace {
        uint32_t handleArg(JSContext *ctx, JSValueConst *argv, int index) {
            return js::toU32(ctx, argv[index]);
        }

        JSValue jsCreatePrimitive(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2);
            if (!driver) return JS_NewUint32(ctx, 0);

            js::BorrowedString type(ctx, argv[0]);
            js::BorrowedString props(ctx, argv[1]);
            noteJsonProps(*runtimeImpl(ctx), props.size());

            return JS_NewUint32(ctx, driver->createPrimitive(type.data(), props.data(), props.size()));
        }

        JSValue jsDestroyPrimitive(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1))
                driver->destroyPrimitive(handleArg(ctx, argv, 0));

            return JS_UNDEFINED;
        }

        JSValue jsSetProps(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2);
            if (!driver) return JS_UNDEFINED;

            const uint32_t handle = handleArg(ctx, argv, 0);
            js::BorrowedString props(ctx, argv[1]);
            noteJsonProps(*runtimeImpl(ctx), props.size());
            driver->setProps(handle, props.data(), props.size());

            return JS_UNDEFINED;
        }

        JSValue jsAppendChild(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2)) {
                driver->appendChild(handleArg(ctx, argv, 0), handleArg(ctx, argv, 1));
            }

            return JS_UNDEFINED;
        }

        JSValue jsRemoveChild(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 2)) {
                driver->removeChild(handleArg(ctx, argv, 0), handleArg(ctx, argv, 1));
            }

            return JS_UNDEFINED;
        }

        JSValue jsInsertBefore(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 3)) {
                driver->insertBefore(handleArg(ctx, argv, 0), handleArg(ctx, argv, 1), handleArg(ctx, argv, 2));
            }

            return JS_UNDEFINED;
        }

        JSValue jsSetRoot(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            if (IPrimitiveDriver *driver = bindings::driverFor(ctx, argc, 1)) driver->setRoot(handleArg(ctx, argv, 0));

            return JS_UNDEFINED;
        }
    }

    void installEngineTreeBindings(JSRuntime::Impl &impl) {
        JSContext *ctx = impl.ctx;
        JSValueConst ns = impl.engineNs;
        bindings::defineFunction<jsCreatePrimitive>(ctx, ns, "createPrimitive", 2);
        bindings::defineFunction<jsDestroyPrimitive>(ctx, ns, "destroyPrimitive", 1);
        bindings::defineFunction<jsSetProps>(ctx, ns, "setProps", 2);
        bindings::defineFunction<jsAppendChild>(ctx, ns, "appendChild", 2);
        bindings::defineFunction<jsRemoveChild>(ctx, ns, "removeChild", 2);
        bindings::defineFunction<jsInsertBefore>(ctx, ns, "insertBefore", 3);
        bindings::defineFunction<jsSetRoot>(ctx, ns, "setRoot", 1);
    }
}
