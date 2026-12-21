#include "report.h"

#include <utility>

namespace creact::bench {
    namespace {
        std::vector<double> columnSamples(const std::vector<FrameSample> &samples, size_t column) {
            std::vector<double> values;
            values.reserve(samples.size());
            for (const FrameSample &sample: samples) values.push_back(sample.ms[column]);

            return values;
        }
    }

    SceneResult summarizeScene(std::string name, const std::vector<FrameSample> &samples, MemorySnapshot memory) {
        SceneResult result;
        result.name = std::move(name);
        result.frames = int(samples.size());
        for (size_t column = 0; column < kColumnCount; ++column) {
            result.columns[column] = summarize(columnSamples(samples, column));
        }
        result.memory = std::move(memory);

        return result;
    }

    std::optional<int64_t> privateBytes(const MemorySnapshot &memory) {
        if (!memory.process) return std::nullopt;

        return memory.process->privateBytes;
    }

    std::optional<int64_t> workingSetBytes(const MemorySnapshot &memory) {
        if (!memory.process) return std::nullopt;

        return memory.process->workingSetBytes;
    }
}
