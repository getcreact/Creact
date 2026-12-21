#ifndef CREACT_RENDER_NODE_MEDIA_H
#define CREACT_RENDER_NODE_MEDIA_H

#include "render/style/color.h"

#include <cstdint>
#include <string>

namespace creact {
    constexpr Color kDefaultImageTint{1, 1, 1, 1};

    struct MediaState {
        struct SvgContent {
            std::string markup;
            float intrinsicW = 0;
            float intrinsicH = 0;
            uint32_t revision = 0;
            std::string asset;
        };

        struct GifPlayback {
            std::string asset;
        };

        struct ImageNatural {
            float width = 0;
            float height = 0;
        };

        std::string imageAsset;
        Color imageTint = kDefaultImageTint;
        float uvX = 0, uvY = 0, uvW = 1, uvH = 1;
        float sliceTop = 0, sliceRight = 0, sliceBottom = 0, sliceLeft = 0;
        float assetW = 0, assetH = 0;
        SvgContent svg;
        GifPlayback gif;
        ImageNatural image;
    };

    inline const MediaState kNoMedia{};
}

#endif
