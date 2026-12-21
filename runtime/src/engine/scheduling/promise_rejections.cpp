#include "engine/scheduling/promise_rejections.h"

#include "diagnostics/log.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <algorithm>

namespace creact {
    namespace {
        bool samePromise(JSValueConst a, JSValueConst b) {
            return JS_VALUE_GET_PTR(a) == JS_VALUE_GET_PTR(b);
        }

        void forget(JSContext *ctx, UnhandledRejections &rejections, JSValueConst promise) {
            auto &pending = rejections.pending;
            auto it = std::find_if(pending.begin(), pending.end(),
                                   [&](const Rejection &r) { return samePromise(r.promise, promise); });
            if (it == pending.end()) return;

            JS_FreeValue(ctx, it->promise);
            JS_FreeValue(ctx, it->reason);
            pending.erase(it);
        }

        void onRejection(JSContext *ctx, JSValueConst promise, JSValueConst reason, bool isHandled, void *opaque) {
            auto &rejections = static_cast<JSRuntime::Impl *>(opaque)->rejections;
            if (isHandled) {
                forget(ctx, rejections, promise);

                return;
            }

            rejections.pending.push_back({JS_DupValue(ctx, promise), JS_DupValue(ctx, reason)});
        }
    }

    void trackPromiseRejections(JSRuntime::Impl &impl) {
        JS_SetHostPromiseRejectionTracker(impl.rt, onRejection, &impl);
    }

    void reportUnhandledRejections(JSRuntime::Impl &impl) {
        std::vector<Rejection> reported;
        reported.swap(impl.rejections.pending);
        for (Rejection &r: reported) {
            CREACT_LOG_ERROR("unhandled promise rejection: %s", js::describeWithStack(impl.ctx, r.reason).c_str());
            JS_FreeValue(impl.ctx, r.promise);
            JS_FreeValue(impl.ctx, r.reason);
        }
    }

    void releaseRejections(JSContext *ctx, UnhandledRejections &rejections) {
        for (Rejection &r: rejections.pending) {
            JS_FreeValue(ctx, r.promise);
            JS_FreeValue(ctx, r.reason);
        }
        rejections.pending.clear();
    }
}
