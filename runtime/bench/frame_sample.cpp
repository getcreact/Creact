#include "frame_sample.h"

#include <algorithm>

namespace creact::bench {
    namespace {

        constexpr std::array<std::string_view, kColumnCount> kColumnNames{"js",     "wire",   "animate",
                                                                          "style",  "layout", "draw",
                                                                          "record", "submit", "frame"};

        double stageMs(const StageTimes &stages, Stage stage) {
            return stages[static_cast<size_t>(stage)];
        }

        void set(FrameSample &sample, Column column, double ms) {
            sample.ms[static_cast<size_t>(column)] = ms;
        }
    }

    std::string_view columnName(Column column) {
        return kColumnNames[static_cast<size_t>(column)];
    }

    FrameSample frameSample(const StageTimes &stages, double submitMs, double frameMs) {
        const double wire = stageMs(stages, Stage::Wire);
        FrameSample sample;
        set(sample, Column::Js, std::max(0.0, stageMs(stages, Stage::Js) - wire));
        set(sample, Column::Wire, wire);
        set(sample, Column::Animate, stageMs(stages, Stage::Animate));
        set(sample, Column::Style, stageMs(stages, Stage::Style));
        set(sample, Column::Layout, stageMs(stages, Stage::Layout));
        set(sample, Column::Draw, stageMs(stages, Stage::Draw));
        set(sample, Column::Record, stageMs(stages, Stage::Record));
        set(sample, Column::Submit, submitMs);
        set(sample, Column::Frame, frameMs);

        return sample;
    }
}
