#ifndef CREACT_RENDER_SVG_SVG_MARKUP_H
#define CREACT_RENDER_SVG_SVG_MARKUP_H

#include <string_view>

namespace creact {
    struct SvgIntrinsicSize {
        float width = 0.0f;
        float height = 0.0f;

        bool known() const { return width > 0.0f && height > 0.0f; }
    };

    struct SvgFit {
        bool stretch = false;
        bool slice = false;
        float alignX = 0.5f;
        float alignY = 0.5f;
    };

    SvgIntrinsicSize svgIntrinsicSize(std::string_view markup);

    SvgFit svgFit(std::string_view markup);
}

#endif
