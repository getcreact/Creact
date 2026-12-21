#include "render/style/animation/css_list.h"

#include "core/ascii.h"
#include "render/style/css_scan.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    std::vector<std::string> splitCssList(std::string_view text) {
        std::vector<std::string> items;
        if (trimAscii(text).empty()) return items;

        const char *p = text.data();
        const char *end = p + text.size();
        while (true) {
            const char *comma = cssFindTopComma(p, end);
            items.emplace_back(trimAscii({p, static_cast<size_t>(comma - p)}));
            if (comma >= end) break;

            p = comma + 1;
        }

        return items;
    }
}
