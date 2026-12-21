#include "render/backend/text/font_tables.h"

#include "core/ascii.h"
#include "core/utf8_path.h"
#include "render/backend/text/font_name_table.h"
#include "render/backend/text/font_table_directory.h"
#include "render/backend/text/font_table_view.h"
#include "render/font_weight.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr uint32_t kMaxTableRead = 4u * 1024u * 1024u;

        float fixedAt(const FontTableView &t, size_t offset) {
            return float(int32_t(t.u32(offset))) / 65536.0f;
        }

        void parseOs2(const FontTableView &t, FontTableInfo &out) {
            if (!t.has(0, 68)) return;

            out.hasOs2 = true;
            out.weightClass = t.u16(4);
            out.strikeoutSize = t.i16(26);
            out.strikeoutPosition = t.i16(28);
            out.fsSelection = t.u16(62);
            out.typoAscender = t.i16(68);
            out.typoDescender = t.i16(70);
            out.typoLineGap = t.i16(72);
            out.winAscent = t.u16(74);
            out.winDescent = t.u16(76);
            if (t.u16(0) >= 2 && t.has(86, 4)) {
                out.xHeight = t.i16(86);
                out.capHeight = t.i16(88);
            }
        }

        void parsePost(const FontTableView &t, FontTableInfo &out) {
            if (!t.has(0, 12)) return;

            out.hasPost = true;
            out.underlinePosition = t.i16(8);
            out.underlineThickness = t.i16(10);
        }

        void parseHead(const FontTableView &t, FontTableInfo &out) {
            if (!t.has(0, 46)) return;

            out.hasHead = true;
            out.macStyle = t.u16(44);
        }

        void parseFvar(const FontTableView &t, FontTableInfo &out) {
            if (!t.has(0, 16)) return;

            const size_t axesOffset = t.u16(4);
            const uint16_t axisCount = t.u16(8);
            const uint16_t axisSize = t.u16(10);
            if (axisSize < 20) return;

            for (uint32_t i = 0; i < axisCount; ++i) {
                const size_t axis = axesOffset + size_t(i) * axisSize;
                if (!t.has(axis, 20)) break;

                if (t.u32(axis) != fontTag("wght")) continue;

                out.hasWeightAxis = true;
                out.weightDefault = fixedAt(t, axis + 8);
                break;
            }
        }

        using TableParser = void (*)(const FontTableView &, FontTableInfo &);

        constexpr std::pair<uint32_t, TableParser> kTableParsers[] = {
            {fontTag("head"), parseHead},      {fontTag("OS/2"), parseOs2},  {fontTag("post"), parsePost},
            {fontTag("name"), parseNameTable}, {fontTag("fvar"), parseFvar},
        };

        bool isOutlineTable(uint32_t t) {
            return t == fontTag("glyf") || t == fontTag("CFF ") || t == fontTag("CFF2");
        }

        bool isColorBitmapTable(uint32_t t) {
            return t == fontTag("CBDT") || t == fontTag("sbix");
        }

        using ParsedTables = std::array<FontTableRecord, std::size(kTableParsers)>;

        bool hasTable(const std::vector<FontTableRecord> &tables, bool (*matches)(uint32_t)) {
            return std::ranges::any_of(tables, [&](const FontTableRecord &record) { return matches(record.tag); });
        }

        ParsedTables parsedTablesOf(const std::vector<FontTableRecord> &tables) {
            ParsedTables found{};
            for (const FontTableRecord &record: tables) {
                for (size_t k = 0; k < std::size(kTableParsers); ++k) {
                    if (kTableParsers[k].first == record.tag) found[k] = record;
                }
            }

            return found;
        }

        std::optional<FontTableInfo> parseWith(const FontFileReader &reader, int faceIndex) {
            const std::optional<std::vector<FontTableRecord>> tables = readTableDirectory(reader, faceIndex);
            if (!tables) return std::nullopt;

            FontTableInfo out;
            out.hasOutlines = hasTable(*tables, isOutlineTable);
            out.hasColorBitmaps = hasTable(*tables, isColorBitmapTable);
            const ParsedTables found = parsedTablesOf(*tables);
            for (size_t k = 0; k < found.size(); ++k) {
                if (found[k].length == 0) continue;

                const uint32_t length = std::min(found[k].length, kMaxTableRead);
                if (const std::optional<FontTableView> table = reader.read(found[k].offset, length)) {
                    kTableParsers[k].second(*table, out);
                }
            }

            return out;
        }
    }

    int FontTableInfo::weight() const {
        if (hasOs2 && weightClass >= 1 && weightClass <= 1000) {
            return weightClass < 10 ? weightClass * 100 : weightClass;
        }

        if (hasHead) return (macStyle & 0x0001) ? kFontWeightBold : kFontWeightNormal;

        return 0;
    }

    int FontTableInfo::nominalWeight() const {
        const int w = hasWeightAxis ? int(std::lround(weightDefault)) : weight();

        return w > 0 ? std::clamp(w, 1, 1000) : kFontWeightNormal;
    }

    bool isFontFileExtension(std::string_view extension) {
        const std::string ext = asciiLowered(std::string(extension));

        return ext == ".ttf" || ext == ".otf" || ext == ".ttc" || ext == ".otc";
    }

    int fontFaceCount(std::span<const uint8_t> data) {
        return fontFileFaces(memoryFontReader(data));
    }

    std::optional<FontTableInfo> parseFontTables(std::span<const uint8_t> data, int faceIndex) {
        return parseWith(memoryFontReader(data), faceIndex);
    }

    std::span<const uint8_t> fontTableBytes(std::span<const uint8_t> data, int faceIndex, const char (&name)[5]) {
        const std::optional<std::vector<FontTableRecord>> tables = readTableDirectory(memoryFontReader(data),
                                                                                      faceIndex);
        if (!tables) return {};

        const auto table = std::ranges::find(*tables, fontTag(name), &FontTableRecord::tag);

        return table == tables->end() ? std::span<const uint8_t>() : data.subspan(table->offset, table->length);
    }

    std::optional<FontTableInfo> readFontFileTables(const std::string &utf8Path, int faceIndex) {
        const UniqueFile f = openUtf8File(utf8Path, "rb");
        if (!f) return std::nullopt;

        return parseWith(fileFontReader(f.get()), faceIndex);
    }

    int fontFileFaceCount(const std::string &utf8Path) {
        const UniqueFile f = openUtf8File(utf8Path, "rb");

        return f ? fontFileFaces(fileFontReader(f.get())) : 0;
    }
}
