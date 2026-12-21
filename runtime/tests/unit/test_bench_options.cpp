#include <doctest/doctest.h>

#include "options.h"

#include <string>
#include <vector>

namespace creact::test {
    using namespace creact::bench;

    namespace {
        Options parsed(std::vector<const char *> args) {
            args.insert(args.begin(), "creact_bench");

            return parseOptions(int(args.size()), args.data());
        }

        std::vector<std::string> sceneNames(const Options &options) {
            std::vector<std::string> names;
            for (const Scene *scene: options.scenes) names.emplace_back(scene->name);

            return names;
        }
    }

    TEST_CASE("bench options: every scene but startup runs when no scene is named") {
        const Options options = parsed({"scenes"});

        CHECK(options.valid);
        CHECK(options.scenes.size() == allScenes().size() - 1);
        CHECK(sceneNames(options).front() == "boxes-1k");
    }

    TEST_CASE("bench options: naming startup runs only startup") {
        const Options options = parsed({"scenes", "--scene", "startup"});

        CHECK(options.valid);
        CHECK(sceneNames(options) == std::vector<std::string>{"startup"});
    }

    TEST_CASE("bench options: every flag stores its value") {
        const Options options = parsed(
            {"scenes", "--frames", "7", "--warmup", "2", "--driver", "vulkan", "--json", "o.json", "--memory-only",
             "--scene", "text"});

        CHECK(options.valid);
        CHECK(options.settings.scenesRoot == "scenes");
        CHECK(options.settings.measuredFrames == 7);
        CHECK(options.settings.warmupFrames == 2);
        CHECK(options.driver == "vulkan");
        CHECK(options.jsonPath == "o.json");
        CHECK(options.memoryOnly);
        CHECK(sceneNames(options) == std::vector<std::string>{"text"});
    }

    TEST_CASE("bench options: memory-only mode without a scene measures only the baseline") {
        const Options options = parsed({"scenes", "--memory-only"});

        CHECK(options.valid);
        CHECK(options.scenes.empty());
    }

    TEST_CASE("bench options: unknown scenes, unknown flags and a missing scenes root are rejected") {
        CHECK_FALSE(parsed({"scenes", "--scene", "nope"}).valid);
        CHECK_FALSE(parsed({"scenes", "--fast"}).valid);
        CHECK_FALSE(parsed({"--frames", "3"}).valid);
        CHECK_FALSE(parsed({"scenes", "--frames", "0"}).valid);
    }
}
