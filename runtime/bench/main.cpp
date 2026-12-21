#include "json_report.h"
#include "memory_probe.h"
#include "offscreen_gpu.h"
#include "options.h"
#include "scene_runner.h"
#include "scenes.h"
#include "table.h"

#include <creact/creact.hpp>

#include <SDL3/SDL.h>

#include <cstdio>
#include <fstream>
#include <optional>
#include <string>
#include <utility>

namespace creact::bench {
    namespace {
        constexpr int kSettleFrames = 30;

        bool initVideo() {
            if (!SDL_GetHint(SDL_HINT_VIDEO_DRIVER)) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");

            return SDL_Init(SDL_INIT_VIDEO);
        }

        bool openGpu(OffscreenGpu &gpu, const Options &options) {
            const auto shadersDir = options.settings.scenesRoot / kStartupScene / "shaders";
            const SDL_GPUShaderFormat formats = shaderFormatsIn(shadersDir);
            if (formats == SDL_GPU_SHADERFORMAT_INVALID) {
                std::fprintf(stderr, "no compiled shader blobs under %s\n", shadersDir.string().c_str());

                return false;
            }

            std::string error;
            if (gpu.open(formats, options.driver, &error)) return true;

            std::fprintf(stderr, "could not open an offscreen GPU device: %s\n", error.c_str());

            return false;
        }

        std::optional<SceneRun> runSceneReportingErrors(OffscreenGpu &gpu, const Options &options, const Scene &scene) {
            std::string error;
            std::optional<SceneRun> run = runScene(gpu, options.settings, scene, &error);
            if (!run) std::fprintf(stderr, "%s\n", error.c_str());

            return run;
        }

        bool runStartup(OffscreenGpu &gpu, const Options &options, Report &report) {
            std::optional<SceneRun> run = runSceneReportingErrors(gpu, options, *findScene(kStartupScene));
            if (!run) return false;

            report.startup = run->startup;
            report.idle = run->afterFirstFrame;
            report.scenes.push_back(std::move(run->result));

            return true;
        }

        bool runSelectedScenes(OffscreenGpu &gpu, const Options &options, Report &report) {
            bool allRan = true;
            for (const Scene *scene: options.scenes) {
                if (scene->name == kStartupScene) continue;

                std::optional<SceneRun> run = runSceneReportingErrors(gpu, options, *scene);
                if (run) report.scenes.push_back(std::move(run->result));

                allRan = allRan && run.has_value();
            }

            return allRan;
        }

        bool writeJson(const std::string &path, const Report &report) {
            if (path.empty()) return true;

            std::ofstream out(path, std::ios::binary);
            out << toJson(report);

            return bool(out);
        }

        std::optional<MemorySnapshot> settledMemory(OffscreenGpu &gpu) {
            if (!gpu.renderEmptyFrames(kSettleFrames)) return std::nullopt;

            return memorySnapshot();
        }

        std::optional<SceneResult> runSceneThenDestroyHostTwice(OffscreenGpu &gpu, const Options &options,
                                                                const Scene &scene) {
            std::optional<SceneRun> run = runSceneReportingErrors(gpu, options, scene);
            if (!run) return std::nullopt;

            run->result.afterHostDestroyed = settledMemory(gpu);
            if (runSceneReportingErrors(gpu, options, scene)) run->result.afterSecondHostDestroyed = settledMemory(gpu);

            return std::move(run->result);
        }

        bool runMemoryOnly(OffscreenGpu &gpu, const Options &options, Report &report) {
            if (!gpu.renderEmptyFrames(kSettleFrames)) return false;

            report.baseline = memorySnapshot();
            bool allRan = true;
            for (const Scene *scene: options.scenes) {
                std::optional<SceneResult> result = runSceneThenDestroyHostTwice(gpu, options, *scene);
                if (result) report.scenes.push_back(std::move(*result));

                allRan = allRan && result.has_value();
            }

            return allRan;
        }

        bool runFullBench(OffscreenGpu &gpu, const Options &options, Report &report) {
            return runStartup(gpu, options, report) && runSelectedScenes(gpu, options, report);
        }

        int runBench(const Options &options) {
            OffscreenGpu gpu;
            if (!openGpu(gpu, options)) return 1;

            Report report;
            report.driver = gpu.driverName();
            report.warmup = options.settings.warmupFrames;
            report.frames = options.settings.measuredFrames;
            const bool allRan = options.memoryOnly ? runMemoryOnly(gpu, options, report)
                                                   : runFullBench(gpu, options, report);
            report.peak = processMemory();
            std::fputs(formatReport(report).c_str(), stdout);
            if (!writeJson(options.jsonPath, report)) {
                std::fprintf(stderr, "could not write %s\n", options.jsonPath.c_str());

                return 1;
            }

            return allRan ? 0 : 1;
        }
    }
}

int main(int argc, char **argv) {
    using namespace creact::bench;

    const Options options = parseOptions(argc, argv);
    if (!options.valid) {
        printUsage(argv[0]);

        return 2;
    }

    creact::setLogLevel(CREACT_LOG_LEVEL_WARN);
    if (!initVideo()) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());

        return 1;
    }

    const int exitCode = runBench(options);
    SDL_Quit();

    return exitCode;
}
