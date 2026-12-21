#ifndef CREACT_BENCH_MEMORY_PROBE_H
#define CREACT_BENCH_MEMORY_PROBE_H

#include <cstdint>
#include <optional>

namespace creact::bench {
    struct ProcessMemory {
        int64_t privateBytes = 0;
        int64_t workingSetBytes = 0;
        int64_t peakPrivateBytes = 0;
        int64_t peakWorkingSetBytes = 0;
    };

    struct GpuMemory {
        int64_t localBytes = 0;
        int64_t nonLocalBytes = 0;
    };

    std::optional<ProcessMemory> processMemory();

    std::optional<GpuMemory> gpuMemory();

    std::optional<double> processUptimeMs();
}

#endif
