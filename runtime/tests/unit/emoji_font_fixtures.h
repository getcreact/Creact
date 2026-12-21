#ifndef CREACT_TESTS_UNIT_EMOJI_FONT_FIXTURES_H
#define CREACT_TESTS_UNIT_EMOJI_FONT_FIXTURES_H

#include "synthetic_bitmap_font.h"
#include "synthetic_font.h"

#include <cstdint>
#include <vector>

namespace creact::test {
    inline constexpr char32_t kGrinning = 0x1F600;
    inline constexpr uint16_t kGrinningGlyph = 4;
    inline constexpr Rgba8 kEmojiRed{255, 0, 0, 255};

    inline std::vector<FontTable> lettersAndHollowGrin() {
        return syntheticFaceTables(
            {.family = "Emoji Text", .coverage = {{U' ', U' '}, {U'A', U'B'}}, .hollow = {{kGrinning, kGrinning}}});
    }

    inline StrikeImage grinStrike(int ppem, Rgba8 color = kEmojiRed) {
        return StrikeImage{ppem, kGrinningGlyph, ppem, ppem, 0, ppem * 4 / 5, color};
    }

    inline std::vector<uint8_t> cbdtEmojiFont(const std::vector<StrikeImage> &strikes) {
        return withTables(lettersAndHollowGrin(), cbdtTables(strikes));
    }

    inline std::vector<uint8_t> bitmapOnlyEmojiFont(const std::vector<StrikeImage> &strikes) {
        return withTables(withoutOutlines(lettersAndHollowGrin()), cbdtTables(strikes));
    }
}

#endif
