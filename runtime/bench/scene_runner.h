#ifndef CREACT_BENCH_SCENE_RUNNER_H
#define CREACT_BENCH_SCENE_RUNNER_H

#include "offscreen_gpu.h"
#include "options.h"
#include "report.h"
#include "scenes.h"

#include <optional>
#include <string>

namespace creact::bench {
    struct SceneRun {
        SceneResult result;
        Startup startup;
        MemorySnapshot afterFirstFrame;
    };

    std::optional<SceneRun> runScene(OffscreenGpu &gpu, const RunSettings &settings, const Scene &scene,
                                     std::string *error);

    MemorySnapshot memorySnapshot();
}

#endif
