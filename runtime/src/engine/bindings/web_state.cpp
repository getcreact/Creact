#include "engine/bindings/web_state.h"

#include "engine/runtime_impl.h"

#include <atomic>

namespace creact {
    uint64_t nextWebId() {
        static std::atomic<uint64_t> next{1};

        return next.fetch_add(1, std::memory_order_relaxed);
    }

    WebState *webState(JSContext *ctx) {
        auto *impl = runtimeImpl(ctx);

        return impl ? impl->web.get() : nullptr;
    }

    IWebPlatform *webPlatform(JSContext *ctx) {
        auto *impl = runtimeImpl(ctx);

        return impl ? impl->opts.platform : nullptr;
    }
}
