#include "render/backend/text/font_name_table.h"

#include "core/utf8.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace creact {
    namespace {
        constexpr size_t kNameIds = 26;
        constexpr int kUnranked = 100;

        constexpr uint16_t kMacRoman[128] = {
            0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1, 0x00E0, 0x00E2, 0x00E4, 0x00E3, 0x00E5,
            0x00E7, 0x00E9, 0x00E8, 0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3, 0x00F2, 0x00F4,
            0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC, 0x2020, 0x00B0, 0x00A2, 0x00A3, 0x00A7, 0x2022, 0x00B6,
            0x00DF, 0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8, 0x221E, 0x00B1, 0x2264, 0x2265,
            0x00A5, 0x00B5, 0x2202, 0x2211, 0x220F, 0x03C0, 0x222B, 0x00AA, 0x00BA, 0x03A9, 0x00E6, 0x00F8, 0x00BF,
            0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB, 0x00BB, 0x2026, 0x00A0, 0x00C0, 0x00C3, 0x00D5,
            0x0152, 0x0153, 0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0x00F7, 0x25CA, 0x00FF, 0x0178, 0x2044,
            0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02, 0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1,
            0x00CB, 0x00C8, 0x00CD, 0x00CE, 0x00CF, 0x00CC, 0x00D3, 0x00D4, 0xF8FF, 0x00D2, 0x00DA, 0x00DB, 0x00D9,
            0x0131, 0x02C6, 0x02DC, 0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7,
        };

        std::string decodeUtf16Be(const FontTableView &text) {
            std::string out;
            for (size_t i = 0; i + 1 < text.bytes.size(); i += 2) {
                uint32_t cp = text.u16(i);
                if (cp >= 0xD800 && cp <= 0xDFFF) {
                    const uint32_t lo = text.u16(i + 2);
                    const bool paired = cp <= 0xDBFF && lo >= 0xDC00 && lo <= 0xDFFF;
                    cp = paired ? 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00) : kReplacementCharacter;
                    if (paired) i += 2;
                }
                if (cp != 0) appendUtf8(&out, cp);
            }

            return out;
        }

        std::string decodeMacRoman(const FontTableView &text) {
            std::string out;
            for (size_t i = 0; i < text.bytes.size(); ++i) {
                const uint8_t c = text.bytes[i];
                if (c != 0) appendUtf8(&out, c < 0x80 ? uint32_t(c) : uint32_t(kMacRoman[c - 0x80]));
            }

            return out;
        }

        constexpr size_t kNameRecordsAt = 6;
        constexpr size_t kNameRecordSize = 12;
        constexpr uint16_t kUnicodePlatform = 0;
        constexpr uint16_t kMacPlatform = 1;
        constexpr uint16_t kWindowsPlatform = 3;
        constexpr uint16_t kUsEnglish = 0x0409;
        constexpr uint16_t kFamilyName = 1;
        constexpr uint16_t kFullName = 4;
        constexpr uint16_t kPostScriptName = 6;
        constexpr uint16_t kTypographicFamilyName = 16;

        struct NameRecord {
            uint16_t platform = 0;
            uint16_t encoding = 0;
            uint16_t language = 0;
            uint16_t nameId = 0;
            size_t length = 0;
            size_t offset = 0;
        };

        struct BestName {
            std::string text;
            int rank = kUnranked;
        };

        NameRecord nameRecordAt(const FontTableView &t, size_t at) {
            return NameRecord{t.u16(at), t.u16(at + 2), t.u16(at + 4), t.u16(at + 6), t.u16(at + 8), t.u16(at + 10)};
        }

        std::optional<int> rankOf(const NameRecord &r) {
            if (r.platform == kWindowsPlatform && (r.encoding == 0 || r.encoding == 1 || r.encoding == 10)) {
                if (r.language == kUsEnglish) return 0;

                return (r.language & 0xFF) == 0x09 ? 1 : 3;
            }

            if (r.platform == kUnicodePlatform) return 2;

            if (r.platform == kMacPlatform && r.encoding == 0) return r.language == 0 ? 4 : 5;

            return std::nullopt;
        }

        std::string decodedName(const FontTableView &t, size_t storage, const NameRecord &r) {
            const FontTableView raw{t.slice(storage + r.offset, r.length)};

            return r.platform == kMacPlatform ? decodeMacRoman(raw) : decodeUtf16Be(raw);
        }

        void offerName(std::array<BestName, kNameIds> &best, const FontTableView &t, size_t storage,
                       const NameRecord &r) {
            const std::optional<int> rank = rankOf(r);
            if (r.nameId >= kNameIds || !rank || *rank >= best[r.nameId].rank) return;

            std::string text = decodedName(t, storage, r);
            if (!text.empty()) best[r.nameId] = BestName{std::move(text), *rank};
        }
    }

    void parseNameTable(const FontTableView &t, FontTableInfo &out) {
        const size_t count = t.u16(2);
        const size_t storage = t.u16(4);
        std::array<BestName, kNameIds> best;
        for (size_t i = 0; i < count && t.has(kNameRecordsAt + i * kNameRecordSize, kNameRecordSize); ++i) {
            offerName(best, t, storage, nameRecordAt(t, kNameRecordsAt + i * kNameRecordSize));
        }

        const std::string &typographic = best[kTypographicFamilyName].text;
        out.legacyFamily = best[kFamilyName].text;
        out.family = typographic.empty() ? out.legacyFamily : typographic;
        out.fullName = best[kFullName].text;
        out.postScriptName = best[kPostScriptName].text;
    }
}
