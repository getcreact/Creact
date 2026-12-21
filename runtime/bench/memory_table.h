#ifndef CREACT_BENCH_MEMORY_TABLE_H
#define CREACT_BENCH_MEMORY_TABLE_H

#include "report.h"

#include <cstdint>
#include <optional>
#include <string>

namespace creact::bench {
    std::string formatAddedMegabytes(std::optional<int64_t> bytes);

    std::string formatAddedMemory(const Report &report);
}

#endif
