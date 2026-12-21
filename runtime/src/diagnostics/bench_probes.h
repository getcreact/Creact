#ifndef CREACT_DIAGNOSTICS_BENCH_PROBES_H
#define CREACT_DIAGNOSTICS_BENCH_PROBES_H

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

struct JSRuntime;

namespace creact::bench {
    enum class Stage { Bundle, Js, Wire, Animate, Style, Layout, Draw, Record, Count };

    enum class Gauge { Nodes, GlyphAtlases, LayerTargets, Count };

    inline constexpr size_t kStageCount = static_cast<size_t>(Stage::Count);
    inline constexpr size_t kGaugeCount = static_cast<size_t>(Gauge::Count);

    using StageTimes = std::array<double, kStageCount>;

    struct GaugeValue {
        int64_t count = 0;
        int64_t bytes = 0;
    };

    using Gauges = std::array<GaugeValue, kGaugeCount>;

    struct JsHeap {
        int64_t mallocBytes = 0;
        int64_t usedBytes = 0;
        int64_t objects = 0;
    };

    void addStageTime(Stage stage, double ms);

    StageTimes takeStageTimes();

    void adjustGauge(Gauge gauge, int64_t count, int64_t bytes);

    Gauges gauges();

    void trackJsRuntime(::JSRuntime *rt);

    void untrackJsRuntime(::JSRuntime *rt);

    JsHeap jsHeap();

    class ScopedStage {
    public:
        explicit ScopedStage(Stage stage) : stage_(stage), start_(std::chrono::steady_clock::now()) {}

        ~ScopedStage() {
            const auto elapsed = std::chrono::steady_clock::now() - start_;
            addStageTime(stage_, std::chrono::duration<double, std::milli>(elapsed).count());
        }

        ScopedStage(const ScopedStage &) = delete;

        ScopedStage &operator=(const ScopedStage &) = delete;

    private:
        Stage stage_;
        std::chrono::steady_clock::time_point start_;
    };
}

#if defined(CREACT_BENCH) && CREACT_BENCH
#define CREACT_BENCH_CAT2(a, b) a##b
#define CREACT_BENCH_CAT(a, b) CREACT_BENCH_CAT2(a, b)
#define CREACT_BENCH_STAGE(stage) \
    ::creact::bench::ScopedStage CREACT_BENCH_CAT(_creact_bench_stage_, __LINE__)(::creact::bench::Stage::stage)
#define CREACT_BENCH_GAUGE(gauge, count, bytes) \
    ::creact::bench::adjustGauge(::creact::bench::Gauge::gauge, (count), (bytes))
#define CREACT_BENCH_TRACK_JS_RUNTIME(rt) ::creact::bench::trackJsRuntime(rt)
#define CREACT_BENCH_UNTRACK_JS_RUNTIME(rt) ::creact::bench::untrackJsRuntime(rt)
#else
#define CREACT_BENCH_STAGE(stage) ((void) 0)
#define CREACT_BENCH_GAUGE(gauge, count, bytes) ((void) 0)
#define CREACT_BENCH_TRACK_JS_RUNTIME(rt) ((void) 0)
#define CREACT_BENCH_UNTRACK_JS_RUNTIME(rt) ((void) 0)
#endif

#endif
