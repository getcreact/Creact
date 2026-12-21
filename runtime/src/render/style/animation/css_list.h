#ifndef CREACT_RENDER_STYLE_ANIMATION_CSS_LIST_H
#define CREACT_RENDER_STYLE_ANIMATION_CSS_LIST_H

#include <string>
#include <string_view>
#include <vector>

namespace creact {
    std::vector<std::string> splitCssList(std::string_view text);
}

#endif
