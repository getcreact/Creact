#ifndef CREACT_RENDER_NODE_HANDLE_H
#define CREACT_RENDER_NODE_HANDLE_H

#include <cstdint>

namespace creact {
    inline constexpr uint32_t kNodeHandleIndexBits = 24;
    inline constexpr uint32_t kNodeHandleIndexMask = (1u << kNodeHandleIndexBits) - 1u;

    constexpr uint32_t nodeHandleIndex(uint32_t handle) {
        return handle & kNodeHandleIndexMask;
    }
}

#endif
