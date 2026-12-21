#ifndef CREACT_BENCH_SCENES_H
#define CREACT_BENCH_SCENES_H

#include <span>
#include <string_view>

namespace creact::bench {
    enum class SceneInput { None, Wheel };

    struct Scene {
        std::string_view name;
        SceneInput input = SceneInput::None;
    };

    inline constexpr std::string_view kStartupScene = "startup";

    std::span<const Scene> allScenes();

    const Scene *findScene(std::string_view name);
}

#endif
