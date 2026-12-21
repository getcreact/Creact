#include "render/backend/text/font_table_directory.h"

#include "render/backend/text/font_tables.h"

#include <utility>

namespace creact {
    namespace {
        constexpr uint32_t kMaxTables = 512;
        constexpr uint32_t kMaxCollectionFaces = 4096;
        constexpr uint32_t kOffsetTableSize = 12;
        constexpr uint32_t kTableRecordSize = 16;

        struct FileHeader {
            bool collection = false;
            int faces = 0;
        };

        bool isSfntVersion(uint32_t v) {
            return v == 0x00010000u || v == fontTag("OTTO") || v == fontTag("true") || v == fontTag("typ1");
        }

        FileHeader readHeader(const FontFileReader &reader) {
            const std::optional<FontTableView> h = reader.read(0, kOffsetTableSize);
            if (!h) return {};

            const uint32_t version = h->u32(0);
            if (version != fontTag("ttcf")) return {false, isSfntVersion(version) ? 1 : 0};

            const uint32_t n = h->u32(8);

            return {true, n > 0 && n < kMaxCollectionFaces ? int(n) : 0};
        }

        std::optional<uint32_t> faceOffset(const FontFileReader &reader, int faceIndex) {
            const FileHeader header = readHeader(reader);
            if (faceIndex < 0 || faceIndex >= header.faces) return std::nullopt;

            if (!header.collection) return 0u;

            const std::optional<FontTableView> entry = reader.read(kOffsetTableSize + uint32_t(faceIndex) * 4, 4);

            return entry ? std::optional(entry->u32(0)) : std::nullopt;
        }

        FontTableRecord recordAt(const FontTableView &records, uint32_t index) {
            const size_t at = size_t(index) * kTableRecordSize;

            return FontTableRecord{records.u32(at), records.u32(at + 8), records.u32(at + 12)};
        }
    }

    FontFileReader memoryFontReader(std::span<const uint8_t> data) {
        const auto read = [whole = FontTableView{data}](uint32_t offset, uint32_t length) {
            const bool readable = whole.bytes.data() && whole.has(offset, length);

            return readable ? std::optional(FontTableView{whole.slice(offset, length)}) : std::nullopt;
        };

        return FontFileReader{data.size(), read};
    }

    FontFileReader fileFontReader(std::FILE *file) {
        const long end = std::fseek(file, 0, SEEK_END) == 0 ? std::ftell(file) : -1;
        const uint64_t size = end < 0 ? 0 : uint64_t(end);
        auto read = [file, size, buffer = std::vector<uint8_t>()](
                        uint32_t offset, uint32_t length) mutable -> std::optional<FontTableView> {
            if (offset > size || length > size - offset || std::fseek(file, long(offset), SEEK_SET) != 0) {
                return std::nullopt;
            }

            buffer.resize(length);
            if (length != 0 && std::fread(buffer.data(), 1, length, file) != length) return std::nullopt;

            return FontTableView{buffer};
        };

        return FontFileReader{size, std::move(read)};
    }

    int fontFileFaces(const FontFileReader &reader) {
        return readHeader(reader).faces;
    }

    std::optional<std::vector<FontTableRecord>> readTableDirectory(const FontFileReader &reader, int faceIndex) {
        const std::optional<uint32_t> base = faceOffset(reader, faceIndex);
        if (!base) return std::nullopt;

        const std::optional<FontTableView> offsets = reader.read(*base, kOffsetTableSize);
        if (!offsets || !isSfntVersion(offsets->u32(0))) return std::nullopt;

        const uint32_t numTables = offsets->u16(4);
        if (numTables == 0 || numTables > kMaxTables) return std::nullopt;

        const std::optional<FontTableView> records = reader.read(*base + kOffsetTableSize,
                                                                 numTables * kTableRecordSize);
        if (!records) return std::nullopt;

        std::vector<FontTableRecord> tables;
        tables.reserve(numTables);
        for (uint32_t i = 0; i < numTables; ++i) {
            const FontTableRecord record = recordAt(*records, i);
            if (!reader.holds(record)) return std::nullopt;

            tables.push_back(record);
        }

        return tables;
    }
}
