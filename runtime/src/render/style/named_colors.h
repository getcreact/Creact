#ifndef CREACT_RENDER_STYLE_NAMED_COLORS_H
#define CREACT_RENDER_STYLE_NAMED_COLORS_H

#include <cstdint>
#include <optional>
#include <string_view>

namespace creact {
    std::optional<uint32_t> namedColorRgba(std::string_view name);
}

#endif
