#include "options.h"

#include <cstdio>
#include <cstdlib>

namespace creact::bench {
    namespace {
        std::string valueAfter(int &i, int argc, const char *const *argv) {
            return i + 1 < argc ? argv[++i] : "";
        }

        int intAfter(int &i, int argc, const char *const *argv) {
            return std::atoi(valueAfter(i, argc, argv).c_str());
        }

        bool addScene(Options &options, const std::string &name) {
            const Scene *scene = findScene(name);
            if (!scene) std::fprintf(stderr, "unknown scene: %s\n", name.c_str());
            else options.scenes.push_back(scene);

            return scene != nullptr;
        }

        bool takeOption(Options &options, int &i, int argc, const char *const *argv) {
            const std::string arg = argv[i];
            if (arg == "--frames") options.settings.measuredFrames = intAfter(i, argc, argv);
            else if (arg == "--warmup") options.settings.warmupFrames = intAfter(i, argc, argv);
            else if (arg == "--scene") return addScene(options, valueAfter(i, argc, argv));
            else if (arg == "--driver") options.driver = valueAfter(i, argc, argv);
            else if (arg == "--json") options.jsonPath = valueAfter(i, argc, argv);
            else if (arg == "--memory-only") options.memoryOnly = true;
            else if (arg[0] != '-' && options.settings.scenesRoot.empty()) options.settings.scenesRoot = arg;
            else return false;

            return true;
        }

        void addAllScenes(Options &options) {
            for (const Scene &scene: allScenes()) {
                if (scene.name != kStartupScene) options.scenes.push_back(&scene);
            }
        }

        bool hasValidSettings(const Options &options) {
            return !options.settings.scenesRoot.empty() && options.settings.measuredFrames > 0 &&
                   options.settings.warmupFrames >= 0;
        }
    }

    Options parseOptions(int argc, const char *const *argv) {
        Options options;
        for (int i = 1; i < argc && options.valid; ++i) options.valid = takeOption(options, i, argc, argv);
        options.valid = options.valid && hasValidSettings(options);
        if (options.scenes.empty() && !options.memoryOnly) addAllScenes(options);

        return options;
    }

    void printUsage(const char *argv0) {
        std::fprintf(stderr,
                     "Usage: %s <scenes_root> [options]\n"
                     "  <scenes_root>   folder with one built app per scene, from scripts/bench.ts\n"
                     "  --frames N      measured frames per scene (default 120)\n"
                     "  --warmup N      unmeasured frames per scene before measuring (default 30)\n"
                     "  --scene NAME    run only this scene, repeatable (startup always runs first)\n"
                     "  --memory-only   measure the GPU-only baseline, then only the named scenes,\n"
                     "                  and report the memory each adds; no scene means baseline only\n"
                     "  --driver NAME   SDL GPU driver, e.g. direct3d12 or vulkan (default auto)\n"
                     "  --json FILE     also write the results as JSON\n",
                     argv0);
    }
}
