#ifndef CREACT_TESTS_UNIT_GIF_BUILDERS_H
#define CREACT_TESTS_UNIT_GIF_BUILDERS_H

#include "gif_fixtures.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    inline const GifColor kGifRed{255, 0, 0};
    inline const GifColor kGifGreen{0, 255, 0};
    inline const GifColor kGifBlue{0, 0, 255};
    inline const GifColor kGifWhite{255, 255, 255};
    inline const std::vector<GifColor> kGifPalette{kGifRed, kGifGreen, kGifBlue, kGifWhite};

    inline std::string disposalGif() {
        const GifFrameSpec full{0, 0, 4, 1, {0, 0, 0, 0}, 5, 1};
        const GifFrameSpec partial{1, 0, 2, 1, {1, 3}, 5, 2, 3};
        const GifFrameSpec restorable{3, 0, 1, 1, {2}, 5, 3};
        const GifFrameSpec corner{0, 0, 1, 1, {3}, 5, 1};

        return buildGif(4, 1, kGifPalette, {full, partial, restorable, corner});
    }

    inline std::string countingGif(const std::vector<uint16_t> &delaysCs, int loops = -1) {
        std::vector<GifFrameSpec> frames;
        for (size_t i = 0; i < delaysCs.size(); ++i) {
            frames.push_back(GifFrameSpec{0, 0, 2, 2, std::vector<uint8_t>(4, uint8_t(i % 4)), delaysCs[i], 1});
        }

        return buildGif(2, 2, kGifPalette, frames, loops);
    }
}

#endif
