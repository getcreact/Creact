#ifndef CREACT_RENDER_STYLE_SHADOW_PARSER_H
#define CREACT_RENDER_STYLE_SHADOW_PARSER_H

#include "render/style/style_limits.inc"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace creact {
    constexpr size_t kMaxShadows = CREACT_MAX_SHADOWS;

    struct ShadowSpec {
        bool present = false;
        bool inset = false;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
        float blur = 0.0f;
        float spread = 0.0f;
        float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    };

    using ShadowList = std::array<ShadowSpec, kMaxShadows>;

    std::optional<ShadowSpec> parseShadow(std::string_view s, std::string *error = nullptr);

    size_t parseShadowList(std::string_view s, std::span<ShadowSpec> out);
}

#endif
