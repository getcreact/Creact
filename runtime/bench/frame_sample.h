#ifndef CREACT_BENCH_FRAME_SAMPLE_H
#define CREACT_BENCH_FRAME_SAMPLE_H

#include "diagnostics/bench_probes.h"

#include <array>
#include <cstddef>
#include <string_view>

namespace creact::bench {
    enum class Column { Js, Wire, Animate, Style, Layout, Draw, Record, Submit, Frame, Count };

    inline constexpr size_t kColumnCount = static_cast<size_t>(Column::Count);

    struct FrameSample {
        std::array<double, kColumnCount> ms{};

        double operator[](Column column) const { return ms[static_cast<size_t>(column)]; }
    };

    std::string_view columnName(Column column);

    FrameSample frameSample(const StageTimes &stages, double submitMs, double frameMs);
}

#endif
