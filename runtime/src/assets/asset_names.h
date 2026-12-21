#ifndef CREACT_ASSETS_ASSET_NAMES_H
#define CREACT_ASSETS_ASSET_NAMES_H

#include <array>

namespace creact::asset_names {
    inline constexpr const char *kBundle = "app.bundle.js";
    inline constexpr const char *kStyles = "creact-styles.json";
    inline constexpr const char *kVars = "creact-vars.json";
    inline constexpr const char *kMediaQueries = "creact-styles-mq.json";
    inline constexpr const char *kKeyframes = "creact-keyframes.json";
    inline constexpr const char *kModules = "creact-modules.json";
    inline constexpr const char *kFontsDir = "fonts";
    inline constexpr const char *kShadersDir = "shaders";

    inline constexpr std::array<const char *, 6> kHotReloadWatched = {
        kBundle, kStyles, kVars, kMediaQueries, kKeyframes, kModules,
    };
}

#endif
