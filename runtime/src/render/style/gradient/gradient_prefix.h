#ifndef CREACT_RENDER_STYLE_GRADIENT_GRADIENT_PREFIX_H
#define CREACT_RENDER_STYLE_GRADIENT_GRADIENT_PREFIX_H

#include "render/style/gradient/gradient_spec.h"

#include <string_view>

namespace creact {
    bool applyGradientPrefix(std::string_view prefix, GradientSpec &spec);
}

#endif
