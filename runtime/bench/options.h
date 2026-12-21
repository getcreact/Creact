#ifndef CREACT_BENCH_OPTIONS_H
#define CREACT_BENCH_OPTIONS_H

#include "scenes.h"

#include <filesystem>
#include <string>
#include <vector>

namespace creact::bench {
    struct RunSettings {
        std::filesystem::path scenesRoot;
        int warmupFrames = 30;
        int measuredFrames = 120;
    };

    struct Options {
        RunSettings settings;
        std::vector<const Scene *> scenes;
        std::string driver;
        std::string jsonPath;
        bool memoryOnly = false;
        bool valid = true;
    };

    Options parseOptions(int argc, const char *const *argv);

    void printUsage(const char *argv0);
}

#endif
