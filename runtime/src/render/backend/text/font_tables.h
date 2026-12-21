#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_TABLES_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_TABLES_H

#include "render/text_metrics.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace creact {
    struct FontTableInfo {
        bool hasOs2 = false;
        int weightClass = 0;
        uint16_t fsSelection = 0;
        int typoAscender = 0, typoDescender = 0, typoLineGap = 0;
        int winAscent = 0, winDescent = 0;
        int strikeoutSize = 0, strikeoutPosition = 0;
        int xHeight = 0, capHeight = 0;

        bool hasPost = false;
        int underlinePosition = 0, underlineThickness = 0;

        bool hasHead = false;
        uint16_t macStyle = 0;

        std::string family, legacyFamily, fullName, postScriptName;

        bool hasWeightAxis = false;
        float weightDefault = 0;

        bool hasOutlines = false;
        bool hasColorBitmaps = false;

        bool italic() const { return hasOs2 ? (fsSelection & 0x0001) != 0 : (macStyle & 0x0002) != 0; }

        bool oblique() const { return hasOs2 && (fsSelection & 0x0200) != 0; }

        bool drawsGlyphs() const { return hasOutlines || hasColorBitmaps; }

        bool useTypoMetrics() const { return hasOs2 && (fsSelection & 0x0080) != 0; }

        FontSlant slant() const {
            return italic() ? FontSlant::Italic : oblique() ? FontSlant::Oblique : FontSlant::Normal;
        }

        int weight() const;

        int nominalWeight() const;
    };

    constexpr uint32_t fontTag(const char (&t)[5]) {
        return (uint32_t(uint8_t(t[0])) << 24) | (uint32_t(uint8_t(t[1])) << 16) | (uint32_t(uint8_t(t[2])) << 8) |
               uint32_t(uint8_t(t[3]));
    }

    bool isFontFileExtension(std::string_view extension);

    int fontFaceCount(std::span<const uint8_t> data);

    std::optional<FontTableInfo> parseFontTables(std::span<const uint8_t> data, int faceIndex);

    std::span<const uint8_t> fontTableBytes(std::span<const uint8_t> data, int faceIndex, const char (&name)[5]);

    std::optional<FontTableInfo> readFontFileTables(const std::string &utf8Path, int faceIndex);

    int fontFileFaceCount(const std::string &utf8Path);
}

#endif
