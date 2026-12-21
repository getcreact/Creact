#include <doctest/doctest.h>

#include "json_report.h"
#include "memory_table.h"
#include "report.h"
#include "string_search.h"
#include "table.h"

#include <string>
#include <vector>

namespace creact::test {
    using namespace creact::bench;

    namespace {
        FrameSample sampleOf(double ms) {
            FrameSample sample;
            sample.ms.fill(ms);

            return sample;
        }

        MemorySnapshot memoryOf(int64_t privateBytes) {
            MemorySnapshot memory;
            memory.process = ProcessMemory{privateBytes, 2 * privateBytes, 3 * privateBytes, 4 * privateBytes};
            memory.jsHeap = JsHeap{1048576, 524288, 1200};
            memory.gauges[static_cast<size_t>(Gauge::Nodes)] = {42, 4200};
            memory.gauges[static_cast<size_t>(Gauge::GlyphAtlases)] = {1, 4194304};

            return memory;
        }

        MemorySnapshot withGpu(MemorySnapshot memory, int64_t localBytes, int64_t nonLocalBytes) {
            memory.gpu = GpuMemory{localBytes, nonLocalBytes};

            return memory;
        }

        Report memoryOnlyReport() {
            Report report;
            report.baseline = withGpu(memoryOf(10485760), 1048576, 0);
            report.scenes.push_back(
                summarizeScene("text", {sampleOf(1.0)}, withGpu(memoryOf(31457280), 9437184, 2097152)));
            report.scenes.back().afterHostDestroyed = withGpu(memoryOf(9437184), 1048576, 0);

            return report;
        }

        Report sampleReport() {
            Report report;
            report.driver = "direct3d12";
            report.warmup = 5;
            report.frames = 3;
            report.startup = Startup{250.0, 120.5, 40.25, 2048};
            report.idle = memoryOf(10485760);
            report.peak = ProcessMemory{0, 0, 31457280, 41943040};
            report.scenes.push_back(
                summarizeScene("boxes-1k", {sampleOf(1.0), sampleOf(2.0), sampleOf(3.0)}, memoryOf(20971520)));

            return report;
        }
    }

    TEST_CASE("bench report: the grid pads every column to its widest cell") {
        const std::string grid = formatGrid({"a", "bb"}, {{"long", "x"}, {"y", "z"}});

        CHECK(grid == "a     bb\nlong  x\ny     z\n");
    }

    TEST_CASE("bench report: numbers print with fixed precision") {
        CHECK(formatMs(1.234) == "1.23");
        CHECK(formatSummary(Summary{1.0, 2.5}) == "1.00 / 2.50");
        CHECK(formatMegabytes(3145728) == "3.0");
        CHECK(formatMegabytes(std::nullopt) == "-");
    }

    TEST_CASE("bench report: a scene summary keeps one median and p95 per column") {
        const SceneResult scene = summarizeScene("s", {sampleOf(1.0), sampleOf(3.0)}, {});

        CHECK(scene.frames == 2);
        CHECK(scene[Column::Layout].median == doctest::Approx(2.0));
        CHECK(scene[Column::Frame].p95 == doctest::Approx(2.9));
    }

    TEST_CASE("bench report: the table shows frame cost, memory, startup and peak") {
        const std::string table = formatReport(sampleReport());

        CHECK(contains(table, "driver direct3d12, 5 warmup + 3 measured frames"));
        CHECK(contains(table, "scene     js           wire"));
        CHECK(contains(table, "boxes-1k  2.00 / 2.90"));
        CHECK(contains(table, "idle"));
        CHECK(contains(table, "20.0"));
        CHECK(contains(table, "1 / 4.0"));
        CHECK(contains(table, "bundle eval"));
        CHECK(contains(table, "40.25 ms"));
        CHECK(contains(table, "peak: private 30.0 MB, working set 40.0 MB"));
    }

    TEST_CASE("bench report: the table says when process memory is unavailable") {
        Report report = sampleReport();
        report.peak.reset();
        report.idle->process.reset();

        const std::string table = formatReport(report);

        CHECK(contains(table, "not available on this OS"));
        CHECK(contains(table, "idle      -"));
    }

    TEST_CASE("bench report: the json carries every stage, memory probe and startup number") {
        const std::string json = toJson(sampleReport());

        CHECK(contains(json, "\"driver\":\"direct3d12\""));
        CHECK(contains(json, "\"frames\":3"));
        CHECK(contains(json, "\"processToFirstFrameMs\":250.0000"));
        CHECK(contains(json, "\"bundleBytes\":2048"));
        CHECK(contains(json, "\"name\":\"boxes-1k\""));
        CHECK(contains(json, "\"layout\":{\"median\":2.0000,\"p95\":2.9000}"));
        CHECK(contains(json, "\"submit\":{"));
        CHECK(contains(json, "\"privateBytes\":20971520"));
        CHECK(contains(json, "\"jsHeap\":{\"mallocBytes\":1048576,\"usedBytes\":524288,\"objects\":1200}"));
        CHECK(contains(json, "\"nodes\":{\"count\":42,\"bytes\":4200}"));
        CHECK(contains(json, "\"peak\":{\"privateBytes\":0"));
    }

    TEST_CASE("bench report: the json writes null for numbers this OS cannot measure") {
        Report report = sampleReport();
        report.startup->processToFirstFrameMs.reset();
        report.peak.reset();

        const std::string json = toJson(report);

        CHECK(contains(json, "\"processToFirstFrameMs\":null"));
        CHECK(contains(json, "\"peak\":null"));
    }

    TEST_CASE("bench report: the json escapes quotes in names") {
        Report report;
        report.driver = "a\"b";

        CHECK(contains(toJson(report), "\"driver\":\"a\\\"b\""));
    }

    TEST_CASE("bench report: the json escapes control characters in names") {
        Report report;
        report.driver = "a\nb\tc";

        CHECK(contains(toJson(report), "\"driver\":\"a\\u000ab\\u0009c\""));
    }

    TEST_CASE("bench report: added memory subtracts the GPU-only baseline from every scene") {
        const std::string table = formatAddedMemory(memoryOnlyReport());

        CHECK(contains(table, "GPU local = dedicated VRAM segment"));
        CHECK(contains(table,
                       "baseline (GPU device only)  10.0        +0.0   20.0            +0.0   1.0           +0.0"));
        CHECK(contains(
            table, "text                        30.0        +20.0  60.0            +40.0  9.0           +8.0   2.0"));
        CHECK(contains(table, "text after host destroyed   9.0         -1.0"));
        CHECK(contains(table, "4.0\n"));
    }

    TEST_CASE("bench report: memory left after a second host of the same scene is reported") {
        Report report = memoryOnlyReport();
        report.scenes.back().afterSecondHostDestroyed = withGpu(memoryOf(11534336), 1048576, 0);

        CHECK(contains(formatAddedMemory(report), "text after second host destroyed  11.0        +1.0"));
        CHECK(contains(toJson(report), "\"afterSecondHostDestroyed\":{\"process\":{\"privateBytes\":11534336"));
        CHECK(contains(toJson(memoryOnlyReport()), "\"afterSecondHostDestroyed\":null"));
    }

    TEST_CASE("bench report: added memory is absent without a baseline and dashes unmeasured numbers") {
        CHECK(formatAddedMemory(sampleReport()).empty());
        CHECK(formatAddedMegabytes(std::nullopt) == "-");
        CHECK(formatAddedMegabytes(-1048576) == "-1.0");
        CHECK(formatAddedMegabytes(0) == "+0.0");
    }

    TEST_CASE("bench report: the json carries the baseline, GPU memory and memory after the host is gone") {
        const std::string json = toJson(memoryOnlyReport());

        CHECK(contains(json, "\"baseline\":{\"process\":{\"privateBytes\":10485760"));
        CHECK(contains(json, "\"gpu\":{\"localBytes\":9437184,\"nonLocalBytes\":2097152}"));
        CHECK(contains(json, "\"afterHostDestroyed\":{\"process\":{\"privateBytes\":9437184"));
        CHECK(contains(toJson(sampleReport()), "\"gpu\":null"));
        CHECK(contains(toJson(sampleReport()), "\"afterHostDestroyed\":null"));
    }
}
