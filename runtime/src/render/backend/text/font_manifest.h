#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_MANIFEST_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_MANIFEST_H

#include "render/font_weight.h"
#include "render/text_metrics.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    inline constexpr const char *kFontManifestAsset = "creact-fonts.json";

    struct UnicodeRange {
        uint32_t first = 0;
        uint32_t last = 0;

        bool operator==(const UnicodeRange &o) const = default;
    };

    struct FontFaceSource {
        std::string url;
        std::string local;
    };

    struct FontFaceRule {
        std::string family;
        int weightMin = kFontWeightNormal;
        int weightMax = kFontWeightNormal;
        FontSlant style = FontSlant::Normal;
        std::vector<FontFaceSource> src;
        std::vector<UnicodeRange> unicodeRange;
    };

    std::optional<std::vector<FontFaceRule>> parseFontManifest(std::string_view json, std::string *error = nullptr);

    std::string fontUrlToAssetPath(std::string_view url);

    bool isUnsupportedFontFormat(std::string_view path);

    bool unicodeRangeCovers(const std::vector<UnicodeRange> &ranges, uint32_t cp);
}

#endif
