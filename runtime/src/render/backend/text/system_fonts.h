#ifndef CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONTS_H
#define CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONTS_H

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    struct SystemFontFamilies {
        std::string sans;
        std::string serif;
        std::string mono;
        std::string emoji;
        std::string sansFile;
        std::string serifFile;
        std::string monoFile;
        std::string emojiFile;

        bool operator==(const SystemFontFamilies &o) const = default;
    };

    std::vector<std::string> wellKnownFontFiles(std::string_view lowerFamily);

    std::vector<std::string_view> wellKnownFontFamilies();

    std::vector<std::string> systemFontDirectories();

    std::span<const char *const> systemFallbackFontPaths();
}

#endif
