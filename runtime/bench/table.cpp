#include "table.h"

#include "memory_table.h"

#include <algorithm>
#include <cstdio>

namespace creact::bench {
    namespace {

        constexpr const char *kMissing = "-";
        constexpr double kBytesPerMegabyte = 1024.0 * 1024.0;
        constexpr double kBytesPerKilobyte = 1024.0;

        std::string printed(const char *format, double value) {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), format, value);

            return buffer;
        }

        std::vector<size_t> columnWidths(const std::vector<Cells> &lines) {
            std::vector<size_t> widths;
            for (const Cells &line: lines) {
                widths.resize(std::max(widths.size(), line.size()), 0);
                for (size_t i = 0; i < line.size(); ++i) widths[i] = std::max(widths[i], line[i].size());
            }

            return widths;
        }

        std::string formatLine(const Cells &cells, const std::vector<size_t> &widths) {
            std::string line;
            for (size_t i = 0; i < cells.size(); ++i) {
                const bool last = i + 1 == cells.size();
                line += last ? cells[i] : cells[i] + std::string(widths[i] - cells[i].size() + 2, ' ');
            }

            return line + "\n";
        }

        std::string formatAligned(const std::vector<Cells> &lines) {
            const std::vector<size_t> widths = columnWidths(lines);
            std::string text;
            for (const Cells &line: lines) text += formatLine(line, widths);

            return text;
        }

        const GaugeValue &gauge(const MemorySnapshot &memory, Gauge which) {
            return memory.gauges[static_cast<size_t>(which)];
        }

        std::string formatCountAndSize(const GaugeValue &value) {
            return std::to_string(value.count) + " / " + formatMegabytes(value.bytes);
        }

        Cells frameCostHeader() {
            Cells header{"scene"};
            for (size_t i = 0; i < kColumnCount; ++i) header.emplace_back(columnName(static_cast<Column>(i)));

            return header;
        }

        Cells frameCostRow(const SceneResult &scene) {
            Cells row{scene.name};
            for (const Summary &summary: scene.columns) row.push_back(formatSummary(summary));

            return row;
        }

        Cells memoryHeader() {
            return {"scene",      "private MB", "working set MB", "js heap MB",
                    "js objects", "nodes",      "glyph atlases",  "layer targets"};
        }

        Cells memoryRow(const std::string &name, const MemorySnapshot &memory) {
            return {
                name,
                formatMegabytes(privateBytes(memory)),
                formatMegabytes(workingSetBytes(memory)),
                formatMegabytes(memory.jsHeap.usedBytes),
                std::to_string(memory.jsHeap.objects),
                std::to_string(gauge(memory, Gauge::Nodes).count),
                formatCountAndSize(gauge(memory, Gauge::GlyphAtlases)),
                formatCountAndSize(gauge(memory, Gauge::LayerTargets))
            };
        }

        std::string formatHeading(const Report &report) {
            return "creact bench: driver " + report.driver + ", " + std::to_string(report.warmup) + " warmup + " +
                   std::to_string(report.frames) + " measured frames per scene\n";
        }

        std::string formatFrameCost(const Report &report) {
            std::vector<Cells> rows;
            for (const SceneResult &scene: report.scenes) rows.push_back(frameCostRow(scene));

            return "\nframe cost in ms, median / p95\n" + formatGrid(frameCostHeader(), rows);
        }

        std::string formatMemory(const Report &report) {
            std::vector<Cells> rows;
            if (report.idle) rows.push_back(memoryRow("idle", *report.idle));
            for (const SceneResult &scene: report.scenes) rows.push_back(memoryRow(scene.name, scene.memory));

            return "\nmemory after each scene (count / MB for GPU textures)\n" + formatGrid(memoryHeader(), rows);
        }

        std::string formatOptionalMs(std::optional<double> ms) {
            return ms ? formatMs(*ms) + " ms" : kMissing;
        }

        std::string formatStartup(const std::optional<Startup> &startup) {
            if (!startup) return "";

            const std::vector<Cells> rows{
                {"process start to first frame", formatOptionalMs(startup->processToFirstFrameMs)},
                {"host create to first frame", formatMs(startup->hostToFirstFrameMs) + " ms"},
                {"bundle eval", formatMs(startup->bundleEvalMs) + " ms"},
                {"bundle size", printed("%.1f KB", double(startup->bundleBytes) / kBytesPerKilobyte)},
            };

            return "\nstartup\n" + formatAligned(rows);
        }

        std::string formatPeak(const std::optional<ProcessMemory> &peak) {
            if (!peak) return "\npeak: process memory not available on this OS\n";

            return "\npeak: private " + formatMegabytes(peak->peakPrivateBytes) + " MB, working set " +
                   formatMegabytes(peak->peakWorkingSetBytes) + " MB\n";
        }
    }

    std::string formatGrid(const Cells &header, const std::vector<Cells> &rows) {
        std::vector<Cells> lines{header};
        lines.insert(lines.end(), rows.begin(), rows.end());

        return formatAligned(lines);
    }

    std::string formatMs(double ms) {
        return printed("%.2f", ms);
    }

    std::string formatSummary(const Summary &summary) {
        return formatMs(summary.median) + " / " + formatMs(summary.p95);
    }

    std::string formatMegabytes(std::optional<int64_t> bytes) {
        if (!bytes) return kMissing;

        return printed("%.1f", double(*bytes) / kBytesPerMegabyte);
    }

    std::string formatReport(const Report &report) {
        return formatHeading(report) + formatFrameCost(report) + formatMemory(report) + formatAddedMemory(report) +
               formatStartup(report.startup) + formatPeak(report.peak);
    }
}
