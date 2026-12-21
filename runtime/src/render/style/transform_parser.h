#ifndef CREACT_RENDER_STYLE_TRANSFORM_PARSER_H
#define CREACT_RENDER_STYLE_TRANSFORM_PARSER_H

#include "render/style/transform_function.h"
#include "render/style/transform_matrix.h"

#include <optional>
#include <string_view>

namespace creact {
    std::optional<TransformList> parseTransformList(std::string_view s);

    std::optional<TransformMatrix2x3> parseTransform(std::string_view s);
}

#endif
