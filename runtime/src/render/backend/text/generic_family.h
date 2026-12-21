#ifndef CREACT_RENDER_BACKEND_TEXT_GENERIC_FAMILY_H
#define CREACT_RENDER_BACKEND_TEXT_GENERIC_FAMILY_H

#include "render/backend/text/system_fonts.h"

#include <string>
#include <string_view>
#include <vector>

namespace creact {
    enum class GenericFamily {
        None,
        SystemUi,
        SansSerif,
        Serif,
        Monospace,
        Cursive,
        Fantasy,
        Emoji,
        Math,
        Fangsong,
        Rounded,
    };

    GenericFamily genericFamilyOf(std::string_view lowerName);

    std::vector<std::string> genericFamilyCandidates(GenericFamily generic, const SystemFontFamilies &host);
}

#endif
