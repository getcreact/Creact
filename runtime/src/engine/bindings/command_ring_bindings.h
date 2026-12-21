#ifndef CREACT_ENGINE_BINDINGS_COMMAND_RING_BINDINGS_H
#define CREACT_ENGINE_BINDINGS_COMMAND_RING_BINDINGS_H

#include "engine/js_runtime.h"
#include "protocol/command_ring.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace creact {
    struct CommandRingState {
        std::unique_ptr<uint8_t[]> storage;
        size_t bytes = 0;
        ring::Decoder decoder;
        bool zeroCopyVerified = false;
        uint64_t flushes = 0;
        bool jsonPathChecked = false;
    };

    void noteJsonProps(JSRuntime::Impl &impl, size_t propsBytes);

    void releaseCommandRing(CommandRingState &ring);
}

#endif
