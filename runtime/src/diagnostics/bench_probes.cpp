#include "diagnostics/bench_probes.h"

namespace creact::bench {
    namespace {
        StageTimes pendingStageTimes{};
        Gauges gaugeTotals{};
    }

    void addStageTime(Stage stage, double ms) {
        pendingStageTimes[static_cast<size_t>(stage)] += ms;
    }

    StageTimes takeStageTimes() {
        const StageTimes taken = pendingStageTimes;
        pendingStageTimes = {};

        return taken;
    }

    void adjustGauge(Gauge gauge, int64_t count, int64_t bytes) {
        GaugeValue &value = gaugeTotals[static_cast<size_t>(gauge)];
        value.count += count;
        value.bytes += bytes;
    }

    Gauges gauges() {
        return gaugeTotals;
    }
}
