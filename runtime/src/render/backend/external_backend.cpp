#include "render/backend/renderer.h"

#include <atomic>

namespace creact {
    namespace {
        std::atomic<RendererBackendFactory> gExternalFactory{nullptr};
    }

    void registerExternalRendererBackend(RendererBackendFactory factory) {
        gExternalFactory.store(factory, std::memory_order_release);
    }

    RendererBackendFactory externalRendererBackend() {
        return gExternalFactory.load(std::memory_order_acquire);
    }
}
