#include "render/image_decode.h"

#include "diagnostics/log.h"
#include "render/generated_images.h"
#include "render/gif/gif_decoder.h"
#include "render/gif/gif_scan.h"

#include <cstdlib>
#include <cstring>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#include <stb_image.h>

namespace creact {
    namespace {
        enum class DecodeFailure { None, Missing, Undecodable, UndecodableGif };

        DecodedImage decodeGifStill(std::vector<uint8_t> bytes) {
            GifDecoder gif;
            if (!gif.open(std::move(bytes)) || !gif.seek(0)) return {};

            return copyPixels(gif.width(), gif.height(), gif.pixels());
        }

        struct DecodeResult {
            DecodedImage image;
            DecodeFailure failure = DecodeFailure::None;
        };

        DecodeResult failedWith(DecodeFailure failure) {
            DecodeResult result;
            result.failure = failure;

            return result;
        }

        DecodeResult decodeStb(std::span<const uint8_t> bytes) {
            int w = 0, h = 0, channels = 0;
            DecodedImage image;
            image.pixels = {
                stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &channels, 4),
                stbi_image_free
            };
            if (!image.pixels || w <= 0 || h <= 0) return failedWith(DecodeFailure::Undecodable);

            image.width = static_cast<uint32_t>(w);
            image.height = static_cast<uint32_t>(h);

            return DecodeResult{std::move(image)};
        }

        DecodeResult decodeRgba(const IAssetSource &assets, const std::string &asset) {
            if (isGeneratedImage(asset)) return DecodeResult{copyGeneratedImage(asset)};

            std::vector<uint8_t> bytes;
            if (!assets.read(asset, bytes) || bytes.empty()) return failedWith(DecodeFailure::Missing);

            if (!isGifData(bytes)) return decodeStb(bytes);

            DecodedImage image = decodeGifStill(std::move(bytes));
            if (!image) return failedWith(DecodeFailure::UndecodableGif);

            return DecodeResult{std::move(image)};
        }

        void warnDecodeFailure(const std::string &asset, DecodeFailure failure) {
            if (failure == DecodeFailure::Missing) {
                CREACT_LOG_WARN("creact: image \"%s\" not found", asset.c_str());
            } else if (failure == DecodeFailure::Undecodable) {
                const char *reason = stbi_failure_reason();
                CREACT_LOG_WARN("creact: image \"%s\" could not be decoded (%s)", asset.c_str(),
                                reason ? reason : "unknown");
            } else if (failure == DecodeFailure::UndecodableGif) {
                CREACT_LOG_WARN("creact: image \"%s\" could not be decoded (corrupt or oversized GIF)", asset.c_str());
            }
        }

        ImageSize gifCanvasSize(std::span<const uint8_t> bytes) {
            const std::optional<GifLayout> layout = scanGif(bytes);
            if (!layout) return {};

            return {layout->width, layout->height};
        }

        ImageSize headerSize(std::span<const uint8_t> bytes) {
            int w = 0, h = 0, channels = 0;
            if (!stbi_info_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &channels)) return {};

            if (w <= 0 || h <= 0) return {};

            return {static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
        }
    }

    DecodedImage copyPixels(uint32_t width, uint32_t height, std::span<const uint32_t> rgba) {
        DecodedImage image;
        if (rgba.empty()) return image;

        auto *pixels = static_cast<uint8_t *>(std::malloc(rgba.size_bytes()));
        if (!pixels) return image;

        std::memcpy(pixels, rgba.data(), rgba.size_bytes());
        image.pixels = {pixels, std::free};
        image.width = width;
        image.height = height;

        return image;
    }

    DecodedImage decodeImage(const IAssetSource &assets, const std::string &asset) {
        return decodeRgba(assets, asset).image;
    }

    ImageSize probeImageSize(const IAssetSource &assets, const std::string &asset) {
        if (isGeneratedImage(asset)) return generatedImageSize(asset);

        std::vector<uint8_t> bytes;
        if (!assets.read(asset, bytes) || bytes.empty()) return {};

        if (isGifData(bytes)) return gifCanvasSize(bytes);

        return headerSize(bytes);
    }

    DecodedImage decodeImageBytes(std::span<const uint8_t> bytes) {
        return decodeStb(bytes).image;
    }

    DecodedImage decodeImageOrWarn(const IAssetSource &assets, const std::string &asset) {
        DecodeResult decoded = decodeRgba(assets, asset);
        warnDecodeFailure(asset, decoded.failure);

        return std::move(decoded.image);
    }
}
