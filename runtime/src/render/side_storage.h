#ifndef CREACT_RENDER_SIDE_STORAGE_H
#define CREACT_RENDER_SIDE_STORAGE_H

#include "diagnostics/bench_probes.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace creact {
    template<class T>
    T &ensureSide(std::unique_ptr<T> &side) {
        if (!side) {
            side = std::make_unique<T>();
            CREACT_BENCH_GAUGE(Nodes, 0, int64_t(sizeof(T)));
        }

        return *side;
    }

    template<class T>
    size_t sideSize(const std::unique_ptr<T> &side) {
        return side ? sizeof(T) : 0;
    }
}

#endif
