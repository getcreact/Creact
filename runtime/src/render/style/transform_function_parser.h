#ifndef CREACT_RENDER_STYLE_TRANSFORM_FUNCTION_PARSER_H
#define CREACT_RENDER_STYLE_TRANSFORM_FUNCTION_PARSER_H

#include "render/style/transform_args.h"
#include "render/style/transform_function.h"

#include <optional>
#include <string_view>

namespace creact {
    std::optional<TransformFunction> parseTransformFunction(std::string_view name, TransformArgs args);
}

#endif
