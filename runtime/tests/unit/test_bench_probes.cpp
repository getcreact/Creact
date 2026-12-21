#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "frame_sample.h"

#include "assets/asset_names.h"
#include "diagnostics/bench_probes.h"

#include <creact/creact.hpp>

#include <chrono>
#include <cstddef>
#include <thread>

namespace creact::test {
    using namespace creact::bench;

    namespace {
        double stage(const StageTimes &times, Stage which) {
            return times[static_cast<size_t>(which)];
        }

        GaugeValue gauge(Gauge which) {
            return gauges()[static_cast<size_t>(which)];
        }

        StageTimes timesWith(double js, double wire) {
            StageTimes times{};
            times[static_cast<size_t>(Stage::Js)] = js;
            times[static_cast<size_t>(Stage::Wire)] = wire;
            times[static_cast<size_t>(Stage::Layout)] = 0.5;

            return times;
        }

        creact::Host::CreateInfo headlessInfo(const TempDir &dir) {
            creact::Host::CreateInfo info;
            info.logicalWidth = 320;
            info.logicalHeight = 240;
            info.assetsRoot = dir.path().string();

            return info;
        }

        constexpr const char *kTwoBoxBundle = "var root = __cr_engine.createPrimitive('box', '{}');"
                                              "__cr_engine.appendChild(root, __cr_engine.createPrimitive('box', '{}'));"
                                              "__cr_engine.setRoot(root);";
    }

    TEST_CASE("bench probes: stage times add up until taken") {
        takeStageTimes();
        addStageTime(Stage::Layout, 1.5);
        addStageTime(Stage::Layout, 2.0);
        addStageTime(Stage::Draw, 0.25);

        const StageTimes taken = takeStageTimes();

        CHECK(stage(taken, Stage::Layout) == doctest::Approx(3.5));
        CHECK(stage(taken, Stage::Draw) == doctest::Approx(0.25));
        CHECK(stage(takeStageTimes(), Stage::Layout) == 0.0);
    }

    TEST_CASE("bench probes: a scoped stage records the time it was alive") {
        takeStageTimes();
        {
            ScopedStage scoped(Stage::Record);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }

        CHECK(stage(takeStageTimes(), Stage::Record) >= 2.0);
    }

    TEST_CASE("bench probes: gauges move by count and bytes") {
        const GaugeValue before = gauge(Gauge::LayerTargets);
        adjustGauge(Gauge::LayerTargets, 2, 4096);
        adjustGauge(Gauge::LayerTargets, -1, -1024);

        CHECK(gauge(Gauge::LayerTargets).count == before.count + 1);
        CHECK(gauge(Gauge::LayerTargets).bytes == before.bytes + 3072);
        adjustGauge(Gauge::LayerTargets, -1, -3072);
    }

    TEST_CASE("bench frame sample: the wire flush is taken out of the js time") {
        const FrameSample sample = frameSample(timesWith(3.0, 1.0), 0.75, 6.0);

        CHECK(sample[Column::Js] == doctest::Approx(2.0));
        CHECK(sample[Column::Wire] == doctest::Approx(1.0));
        CHECK(sample[Column::Layout] == doctest::Approx(0.5));
        CHECK(sample[Column::Submit] == doctest::Approx(0.75));
        CHECK(sample[Column::Frame] == doctest::Approx(6.0));
    }

    TEST_CASE("bench frame sample: js time is never negative") {
        CHECK(frameSample(timesWith(1.0, 1.5), 0.0, 0.0)[Column::Js] == 0.0);
    }

    TEST_CASE("bench frame sample: column names match the table header") {
        CHECK(columnName(Column::Js) == "js");
        CHECK(columnName(Column::Submit) == "submit");
        CHECK(columnName(Column::Frame) == "frame");
    }

    TEST_CASE("bench probes: a headless host reports its bundle, js tick, nodes and js heap") {
        TempDir dir("bench_probes");
        writeFile(dir / creact::asset_names::kBundle, kTwoBoxBundle);
        const int64_t nodesBefore = gauge(Gauge::Nodes).count;
        const int64_t heapBefore = jsHeap().usedBytes;
        takeStageTimes();

        {
            creact::Host host(headlessInfo(dir));
            REQUIRE(host.ok());
            CHECK(stage(takeStageTimes(), Stage::Bundle) > 0.0);

            host.setOpen(true);
            host.tick(1.0f / 60.0f);

            CHECK(stage(takeStageTimes(), Stage::Js) > 0.0);
            CHECK(gauge(Gauge::Nodes).count == nodesBefore + 2);
            CHECK(gauge(Gauge::Nodes).bytes > 0);
            CHECK(jsHeap().usedBytes > heapBefore);
            CHECK(jsHeap().objects > 0);
        }

        CHECK(gauge(Gauge::Nodes).count == nodesBefore);
        CHECK(jsHeap().usedBytes == heapBefore);
    }
}
