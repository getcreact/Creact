#ifndef CREACT_RENDER_IMAGE_DECODE_H
#define CREACT_RENDER_IMAGE_DECODE_H

#include "creact/assets.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <string>

namespace creact {
    struct DecodedImage {
        std::unique_ptr<uint8_t, void (*)(void *)> pixels{nullptr, nullptr};
        uint32_t width = 0;
        uint32_t height = 0;

        explicit operator bool() const { return pixels != nullptr; }

        uint32_t byteSize() const { return width * height * 4u; }
    };

    struct ImageSize {
        uint32_t width = 0;
        uint32_t height = 0;

        explicit operator bool() const { return width > 0 && height > 0; }
    };

    DecodedImage copyPixels(uint32_t width, uint32_t height, std::span<const uint32_t> rgba);

    DecodedImage decodeImage(const IAssetSource &assets, const std::string &asset);

    DecodedImage decodeImageOrWarn(const IAssetSource &assets, const std::string &asset);

    DecodedImage decodeImageBytes(std::span<const uint8_t> bytes);

    ImageSize probeImageSize(const IAssetSource &assets, const std::string &asset);
}

#endif
