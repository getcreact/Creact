#include "json_report.h"

#include <array>
#include <cstdio>
#include <initializer_list>

namespace creact::bench {
    namespace {
        constexpr std::array<const char *, kGaugeCount> kGaugeNames{"nodes", "glyphAtlases", "layerTargets"};

        std::string escaped(char c) {
            if (c == '"' || c == '\\') return std::string{'\\', c};

            if (static_cast<unsigned char>(c) >= 0x20) return std::string(1, c);

            char buffer[8];
            std::snprintf(buffer, sizeof(buffer), "\\u%04x", unsigned(static_cast<unsigned char>(c)));

            return buffer;
        }

        std::string quoted(const std::string &text) {
            std::string out = "\"";
            for (const char c: text) out += escaped(c);

            return out + "\"";
        }

        std::string number(double value) {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.4f", value);

            return buffer;
        }

        std::string field(const char *key, const std::string &value) {
            return quoted(key) + ":" + value;
        }

        std::string object(std::initializer_list<std::string> fields) {
            std::string out = "{";
            for (const std::string &f: fields) out += (out.size() > 1 ? "," : "") + f;

            return out + "}";
        }

        std::string summaryJson(const Summary &summary) {
            return object({field("median", number(summary.median)), field("p95", number(summary.p95))});
        }

        std::string columnsJson(const SceneResult &scene) {
            std::string out = "{";
            for (size_t i = 0; i < kColumnCount; ++i) {
                if (i > 0) out += ",";
                out += quoted(std::string(columnName(static_cast<Column>(i)))) + ":" + summaryJson(scene.columns[i]);
            }

            return out + "}";
        }

        std::string processJson(const std::optional<ProcessMemory> &process) {
            if (!process) return "null";

            return object(
                {field("privateBytes", std::to_string(process->privateBytes)),
                 field("workingSetBytes", std::to_string(process->workingSetBytes)),
                 field("peakPrivateBytes", std::to_string(process->peakPrivateBytes)),
                 field("peakWorkingSetBytes", std::to_string(process->peakWorkingSetBytes))});
        }

        std::string gpuJson(const std::optional<GpuMemory> &gpu) {
            if (!gpu) return "null";

            return object(
                {field("localBytes", std::to_string(gpu->localBytes)),
                 field("nonLocalBytes", std::to_string(gpu->nonLocalBytes))});
        }

        std::string gaugesJson(const Gauges &gauges) {
            std::string out = "{";
            for (size_t i = 0; i < kGaugeCount; ++i) {
                if (i > 0) out += ",";
                out += field(kGaugeNames[i], object(
                                                 {field("count", std::to_string(gauges[i].count)),
                                                  field("bytes", std::to_string(gauges[i].bytes))}));
            }

            return out + "}";
        }

        std::string memoryJson(const MemorySnapshot &memory) {
            return object(
                {field("process", processJson(memory.process)), field("gpu", gpuJson(memory.gpu)),
                 field("jsHeap", object(
                                     {field("mallocBytes", std::to_string(memory.jsHeap.mallocBytes)),
                                      field("usedBytes", std::to_string(memory.jsHeap.usedBytes)),
                                      field("objects", std::to_string(memory.jsHeap.objects))})),
                 field("gauges", gaugesJson(memory.gauges))});
        }

        std::string optionalMemoryJson(const std::optional<MemorySnapshot> &memory) {
            return memory ? memoryJson(*memory) : "null";
        }

        std::string sceneJson(const SceneResult &scene) {
            return object(
                {field("name", quoted(scene.name)), field("frames", std::to_string(scene.frames)),
                 field("stages", columnsJson(scene)), field("memory", memoryJson(scene.memory)),
                 field("afterHostDestroyed", optionalMemoryJson(scene.afterHostDestroyed)),
                 field("afterSecondHostDestroyed", optionalMemoryJson(scene.afterSecondHostDestroyed))});
        }

        std::string scenesJson(const std::vector<SceneResult> &scenes) {
            std::string out = "[";
            for (size_t i = 0; i < scenes.size(); ++i) out += (i > 0 ? "," : "") + sceneJson(scenes[i]);

            return out + "]";
        }

        std::string optionalNumber(std::optional<double> value) {
            return value ? number(*value) : "null";
        }

        std::string startupJson(const std::optional<Startup> &startup) {
            if (!startup) return "null";

            return object(
                {field("processToFirstFrameMs", optionalNumber(startup->processToFirstFrameMs)),
                 field("hostToFirstFrameMs", number(startup->hostToFirstFrameMs)),
                 field("bundleEvalMs", number(startup->bundleEvalMs)),
                 field("bundleBytes", std::to_string(startup->bundleBytes))});
        }
    }

    std::string toJson(const Report &report) {
        return object(
                   {field("driver", quoted(report.driver)), field("warmup", std::to_string(report.warmup)),
                    field("frames", std::to_string(report.frames)), field("startup", startupJson(report.startup)),
                    field("idle", optionalMemoryJson(report.idle)),
                    field("baseline", optionalMemoryJson(report.baseline)), field("peak", processJson(report.peak)),
                    field("scenes", scenesJson(report.scenes))}) +
               "\n";
    }
}
