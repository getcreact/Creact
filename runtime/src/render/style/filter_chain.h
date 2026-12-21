#ifndef CREACT_RENDER_STYLE_FILTER_CHAIN_H
#define CREACT_RENDER_STYLE_FILTER_CHAIN_H

#include "render/style/filter_color_matrix.h"
#include "render/style/shadow_parser.h"

#include <string_view>

namespace creact {
    struct FilterSpec {
        float blur = 0.0f;
        bool hasMatrix = false;
        ColorMatrix matrix = kIdentityColorMatrix;

        bool active() const { return blur > 0.0f || hasMatrix; }
    };

    struct FilterChain {
        FilterSpec filter;
        ShadowSpec dropShadow;
        bool filtersShadow = false;
    };

    bool parseFilterChain(std::string_view value, FilterChain *out);

    bool parseFilterList(std::string_view value, FilterSpec *out);
}

#endif
