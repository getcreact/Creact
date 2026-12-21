#include "engine/js_runtime.h"

#include "diagnostics/bench_probes.h"
#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"
#include "engine/bindings/bindings.h"
#include "engine/bindings/time_zone_hook.h"
#include "engine/bindings/web_bindings.h"
#include "engine/js_exceptions.h"
#include "engine/native_stack.h"
#include "engine/runtime_impl.h"
#include "engine/scheduling/microtasks.h"


#include <limits>
#include <mutex>
#include <utility>

namespace creact {
    namespace {
        void installGlobals(JSContext *ctx, JSValueConst global) {
            installConsoleGlobals(ctx, global);
            installTimerGlobals(ctx, global);
            installAnimationFrameGlobals(ctx, global);
            installMicrotaskGlobals(ctx, global);
            JS_SetPropertyStr(ctx, global, "window", JS_DupValue(ctx, global));
        }

        void installNamespaces(JSRuntime::Impl &impl) {
            JSContext *ctx = impl.ctx;
            impl.engineNs = JS_NewObject(ctx);
            impl.nativeNs = JS_NewObject(ctx);
            impl.inputNs = JS_NewObject(ctx);

            installEngineTreeBindings(impl);
            installVarsBindings(impl);
            installCommandRingBindings(impl);
            installBridgeBindings(impl);
            installViewBindings(impl);
            installNodeGeometryBindings(impl);
            installTextInputBindings(impl);
            installInputBindings(impl);
            installWebBindings(impl);
            installTimeZoneHook(impl);

            JS_SetPropertyStr(ctx, impl.global, "__cr_engine", JS_DupValue(ctx, impl.engineNs));
            JS_SetPropertyStr(ctx, impl.global, "__cr_native", JS_DupValue(ctx, impl.nativeNs));
            JS_SetPropertyStr(ctx, impl.global, "__cr_input", JS_DupValue(ctx, impl.inputNs));
        }

        bool createEngine(JSRuntime::Impl &impl, std::string *error) {
            {
                CREACT_BOOT_PHASE("js.JS_NewRuntime");
                impl.rt = JS_NewRuntime();
            }
            if (!impl.rt) {
                if (error) *error = "JS_NewRuntime returned null";

                return false;
            }

            JS_SetMemoryLimit(impl.rt, impl.opts.memoryLimit);
            applyNativeStackLimit(impl.rt);
            {
                CREACT_BOOT_PHASE("js.JS_NewContext");
                impl.ctx = JS_NewContext(impl.rt);
            }
            if (impl.ctx) {
                CREACT_BENCH_TRACK_JS_RUNTIME(impl.rt);

                return true;
            }

            JS_FreeRuntime(impl.rt);
            impl.rt = nullptr;
            if (error) *error = "JS_NewContext returned null";

            return false;
        }

        void releaseNamespaces(JSRuntime::Impl &impl) {
            for (JSValue *v: {&impl.engineNs, &impl.nativeNs, &impl.inputNs, &impl.global}) {
                JS_FreeValue(impl.ctx, *v);
                *v = JS_UNDEFINED;
            }
        }

        void releaseScriptState(JSRuntime::Impl &impl) {
            JSContext *ctx = impl.ctx;
            abandonQueries(ctx, impl.queries);
            releaseBridgeEvents(ctx, impl.bridge);
            releaseInputSubscribers(ctx, impl.input);
            releaseTimeZoneHook(impl);
            releaseWebBindings(impl);
            JS_FreeValue(ctx, std::exchange(impl.layoutListener, JS_UNDEFINED));
            releaseTimers(ctx, impl.timers);
            releaseAnimationFrames(ctx, impl.animationFrames);
            releaseRejections(ctx, impl.rejections);
            releaseNamespaces(impl);
        }
    }

    JSRuntime::Impl *runtimeImpl(JSContext *ctx) {
        return static_cast<JSRuntime::Impl *>(JS_GetContextOpaque(ctx));
    }

    void JSRuntime::Impl::enterFromHost() const {
        if (rt) applyNativeStackLimit(rt);
    }

    JSRuntime::JSRuntime(Options opts) : impl_(std::make_unique<Impl>(std::move(opts))) {
    }

    JSRuntime::~JSRuntime() {
        shutdown();
    }

    bool JSRuntime::init(std::string *error) {
        if (impl_->initialized) return true;

        if (!impl_->opts.driver) {
            if (error) *error = "JSRuntime::init: no IPrimitiveDriver supplied";

            CREACT_LOG_ERROR("JSRuntime::init: no IPrimitiveDriver supplied");

            return false;
        }

        if (!createEngine(*impl_, error)) return false;

        JS_SetContextOpaque(impl_->ctx, impl_.get());
        trackPromiseRejections(*impl_);
        {
            CREACT_BOOT_PHASE("js.install_bindings");
            impl_->global = JS_GetGlobalObject(impl_->ctx);
            installGlobals(impl_->ctx, impl_->global);
            installNamespaces(*impl_);
        }
        impl_->initialized = true;

        return true;
    }

    double JSRuntime::nowMs() const {
        return impl_->now();
    }

    float JSRuntime::nextDeadlineSeconds() const {
        if (!impl_->initialized) return kNoDeadlineSeconds;

        if (!impl_->animationFrames.frames.empty() || JS_IsJobPending(impl_->rt)) return 0.0f;

        if (!impl_->rejections.pending.empty() || hasPendingBridgeEvents(impl_->bridge)) return 0.0f;

        if (hasPendingWebWork(*impl_)) return 0.0f;

        const double delayMs = earliestTimerFireAt(impl_->timers) - impl_->now();
        if (delayMs == std::numeric_limits<double>::infinity()) return kNoDeadlineSeconds;

        return delayMs > 0.0 ? float(delayMs / 1000.0) : 0.0f;
    }

    void JSRuntime::tick() {
        if (!impl_->initialized) return;

        impl_->enterFromHost();
        drainMicrotasks(*impl_);
        runDueTimers(*impl_);
        runAnimationFrames(*impl_);
        deliverBridgeEvents(*impl_);
        tickWebBindings(*impl_);
        reportUnhandledRejections(*impl_);
    }

    void JSRuntime::pushEvent(std::string_view json) {
        std::lock_guard<std::mutex> g(impl_->bridge.pendingMu);
        if (impl_->initialized) impl_->bridge.pending.emplace_back(json);
    }

    InputDispatchResult JSRuntime::dispatchInputEvent(uint32_t handle, std::string_view eventJSON) {
        if (!impl_->initialized) return {};

        impl_->enterFromHost();

        return dispatchToInputSubscribers(*impl_, handle, eventJSON);
    }

    bool JSRuntime::wantsInputEvent(std::string_view type) const {
        return impl_->initialized && inputTypeWanted(impl_->input, type);
    }

    void JSRuntime::notifyLayout(bool layoutChanged) {
        if (!impl_->initialized) return;

        const bool requested = std::exchange(impl_->layoutNotifyRequested, false);
        if (!(layoutChanged || requested) || !JS_IsFunction(impl_->ctx, impl_->layoutListener)) return;

        impl_->enterFromHost();
        const JSValue listener = JS_DupValue(impl_->ctx, impl_->layoutListener);
        JS_FreeValue(impl_->ctx, js::callReportingErrors(impl_->ctx, listener, 0, nullptr, "layout listener"));
        JS_FreeValue(impl_->ctx, listener);
    }

    void JSRuntime::shutdown() {
        if (!impl_->initialized) return;

        releaseScriptState(*impl_);
        JS_FreeContext(impl_->ctx);
        CREACT_BENCH_UNTRACK_JS_RUNTIME(impl_->rt);
        JS_FreeRuntime(impl_->rt);
        impl_->ctx = nullptr;
        impl_->rt = nullptr;
        releaseCommandRing(impl_->ring);
        impl_->initialized = false;
    }
}
