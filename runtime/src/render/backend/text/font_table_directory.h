#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_TABLE_DIRECTORY_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_TABLE_DIRECTORY_H

#include "render/backend/text/font_table_view.h"

#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    struct FontTableRecord {
        uint32_t tag = 0;
        uint32_t offset = 0;
        uint32_t length = 0;
    };

    struct FontFileReader {
        using Read = std::function<std::optional<FontTableView>(uint32_t offset, uint32_t length)>;

        uint64_t size = 0;
        Read read;

        bool holds(const FontTableRecord &record) const { return uint64_t(record.offset) + record.length <= size; }
    };

    FontFileReader memoryFontReader(std::span<const uint8_t> data);

    FontFileReader fileFontReader(std::FILE *file);

    int fontFileFaces(const FontFileReader &reader);

    std::optional<std::vector<FontTableRecord>> readTableDirectory(const FontFileReader &reader, int faceIndex);
}

#endif
