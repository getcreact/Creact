#ifndef CREACT_RENDER_STYLE_FILTER_COLOR_MATRIX_H
#define CREACT_RENDER_STYLE_FILTER_COLOR_MATRIX_H

#include <array>
#include <optional>
#include <string_view>

namespace creact {
    using ColorMatrix = std::array<float, 20>;

    constexpr ColorMatrix kIdentityColorMatrix = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0};

    std::optional<ColorMatrix> filterColorMatrix(std::string_view name, std::string_view args);

    ColorMatrix composeColorMatrices(const ColorMatrix &first, const ColorMatrix &then);

    bool isIdentityColorMatrix(const ColorMatrix &m);
}

#endif
