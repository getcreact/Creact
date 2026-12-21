#ifndef CREACT_RENDER_STYLE_TRANSFORM_ARGS_H
#define CREACT_RENDER_STYLE_TRANSFORM_ARGS_H

#include <optional>
#include <span>
#include <string_view>

namespace creact {
    using TransformArgs = std::span<const std::string_view>;

    std::optional<TransformArgs> splitTransformArgs(std::string_view text, std::span<std::string_view> storage);

    std::optional<float> transformNumberArg(std::string_view arg);

    std::optional<float> transformScaleArg(std::string_view arg);

    std::optional<float> transformAngleArg(std::string_view arg);

    bool isZeroLengthArg(std::string_view arg);

    bool isNoneOrBlank(std::string_view text);
}

#endif
