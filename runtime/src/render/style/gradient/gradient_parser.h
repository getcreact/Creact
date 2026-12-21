#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_PARSER_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_PARSER_H

#include "render/style/gradient/gradient_spec.h"

#include <optional>
#include <string_view>

namespace creact {
    std::optional<GradientSpec> parseGradient(std::string_view s, std::string_view *rest = nullptr);
}

#endif
