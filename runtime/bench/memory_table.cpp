#include "memory_table.h"

#include "table.h"

#include <array>
#include <vector>

namespace creact::bench {
    namespace {
        using Measure = std::optional<int64_t> (*)(const MemorySnapshot &);

        std::optional<int64_t> gpuLocalBytes(const MemorySnapshot &memory) {
            if (!memory.gpu) return std::nullopt;

            return memory.gpu->localBytes;
        }

        std::optional<int64_t> gpuNonLocalBytes(const MemorySnapshot &memory) {
            if (!memory.gpu) return std::nullopt;

            return memory.gpu->nonLocalBytes;
        }

        int64_t creactTextureBytes(const MemorySnapshot &memory) {
            return memory.gauges[static_cast<size_t>(Gauge::GlyphAtlases)].bytes +
                   memory.gauges[static_cast<size_t>(Gauge::LayerTargets)].bytes;
        }

        constexpr std::array<Measure, 4> kMeasures{privateBytes, workingSetBytes, gpuLocalBytes, gpuNonLocalBytes};

        std::optional<int64_t> difference(std::optional<int64_t> value, std::optional<int64_t> baseline) {
            if (!value || !baseline) return std::nullopt;

            return *value - *baseline;
        }

        Cells addedHeader() {
            return {"scene", "private MB",       "added", "working set MB",        "added", "GPU local MB",
                    "added", "GPU non-local MB", "added", "creact GPU textures MB"};
        }

        Cells addedRow(const std::string &name, const MemorySnapshot &memory, const MemorySnapshot &baseline) {
            Cells row{name};
            for (const Measure measure: kMeasures) {
                row.push_back(formatMegabytes(measure(memory)));
                row.push_back(formatAddedMegabytes(difference(measure(memory), measure(baseline))));
            }
            row.push_back(formatMegabytes(creactTextureBytes(memory)));

            return row;
        }

        std::vector<Cells> sceneRows(const SceneResult &scene, const MemorySnapshot &baseline) {
            std::vector<Cells> rows{addedRow(scene.name, scene.memory, baseline)};
            if (scene.afterHostDestroyed) {
                rows.push_back(addedRow(scene.name + " after host destroyed", *scene.afterHostDestroyed, baseline));
            }

            if (scene.afterSecondHostDestroyed) {
                rows.push_back(
                    addedRow(scene.name + " after second host destroyed", *scene.afterSecondHostDestroyed, baseline));
            }

            return rows;
        }
    }

    std::string formatAddedMegabytes(std::optional<int64_t> bytes) {
        const std::string text = formatMegabytes(bytes);

        return bytes && *bytes >= 0 ? "+" + text : text;
    }

    std::string formatAddedMemory(const Report &report) {
        if (!report.baseline) return "";

        std::vector<Cells> rows{addedRow("baseline (GPU device only)", *report.baseline, *report.baseline)};
        for (const SceneResult &scene: report.scenes) {
            const std::vector<Cells> lines = sceneRows(scene, *report.baseline);
            rows.insert(rows.end(), lines.begin(), lines.end());
        }

        return "\nmemory added by creact (added = minus the baseline; GPU local = dedicated VRAM segment, "
               "GPU non-local = shared system memory segment)\n" +
               formatGrid(addedHeader(), rows);
    }
}
