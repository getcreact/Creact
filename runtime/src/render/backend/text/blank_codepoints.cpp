#include "render/backend/text/blank_codepoints.h"

#include "render/backend/text/codepoint_ranges.h"

#include <algorithm>

namespace creact {
    namespace {
        constexpr CodepointRange kBlankRanges[] = {
            {0x0000, 0x0020},   {0x007F, 0x00A0}, {0x00AD, 0x00AD}, {0x034F, 0x034F},   {0x061C, 0x061C},
            {0x115F, 0x1160},   {0x17B4, 0x17B5}, {0x180B, 0x180F}, {0x2000, 0x200F},   {0x2028, 0x202F},
            {0x205F, 0x206F},   {0x2800, 0x2800}, {0x3000, 0x3000}, {0x3164, 0x3164},   {0xFE00, 0xFE0F},
            {0xFEFF, 0xFEFF},   {0xFFA0, 0xFFA0}, {0xFFF0, 0xFFF8}, {0x1BCA0, 0x1BCA3}, {0x1D173, 0x1D17A},
            {0xE0000, 0xE0FFF},
        };

        static_assert(std::ranges::is_sorted(kBlankRanges, {}, &CodepointRange::first));
    }

    bool rendersBlank(uint32_t cp) {
        return inSortedRanges(kBlankRanges, cp);
    }
}
