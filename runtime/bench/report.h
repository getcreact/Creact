#ifndef CREACT_BENCH_REPORT_H
#define CREACT_BENCH_REPORT_H

#include "frame_sample.h"
#include "memory_probe.h"
#include "stats.h"

#include "diagnostics/bench_probes.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::bench {
    struct MemorySnapshot {
        std::optional<ProcessMemory> process;
        std::optional<GpuMemory> gpu;
        JsHeap jsHeap;
        Gauges gauges{};
    };

    struct SceneResult {
        std::string name;
        int frames = 0;
        std::array<Summary, kColumnCount> columns{};
        MemorySnapshot memory;
        std::optional<MemorySnapshot> afterHostDestroyed;
        std::optional<MemorySnapshot> afterSecondHostDestroyed;

        const Summary &operator[](Column column) const { return columns[static_cast<size_t>(column)]; }
    };

    struct Startup {
        std::optional<double> processToFirstFrameMs;
        double hostToFirstFrameMs = 0.0;
        double bundleEvalMs = 0.0;
        int64_t bundleBytes = 0;
    };

    struct Report {
        std::string driver;
        int warmup = 0;
        int frames = 0;
        std::optional<Startup> startup;
        std::optional<MemorySnapshot> idle;
        std::optional<MemorySnapshot> baseline;
        std::optional<ProcessMemory> peak;
        std::vector<SceneResult> scenes;
    };

    SceneResult summarizeScene(std::string name, const std::vector<FrameSample> &samples, MemorySnapshot memory);

    std::optional<int64_t> privateBytes(const MemorySnapshot &memory);

    std::optional<int64_t> workingSetBytes(const MemorySnapshot &memory);
}

#endif
