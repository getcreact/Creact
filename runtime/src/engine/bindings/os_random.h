#ifndef CREACT_ENGINE_BINDINGS_OS_RANDOM_H
#define CREACT_ENGINE_BINDINGS_OS_RANDOM_H

#include <cstdint>
#include <span>

namespace creact {
    bool fillFromOsRandom(std::span<uint8_t> out);
}

#endif
