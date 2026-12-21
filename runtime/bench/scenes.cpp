#include "scenes.h"

#include <array>

namespace creact::bench {
    namespace {
        constexpr std::array kScenes{
            Scene{kStartupScene}, Scene{"boxes-1k"}, Scene{"boxes-1k-refs"},
            Scene{"boxes-10k"},   Scene{"text"},     Scene{"list", SceneInput::Wheel},
            Scene{"transitions"}, Scene{"effects"},
        };
    }

    std::span<const Scene> allScenes() {
        return kScenes;
    }

    const Scene *findScene(std::string_view name) {
        for (const Scene &scene: kScenes) {
            if (scene.name == name) return &scene;
        }

        return nullptr;
    }
}
