#ifndef CREACT_RENDER_GIF_GIF_SCAN_H
#define CREACT_RENDER_GIF_GIF_SCAN_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    constexpr uint32_t kMaxGifSide = 8192;
    constexpr uint64_t kMaxGifPixels = 4096ull * 4096ull;
    constexpr uint32_t kGifPlaysForever = 0;

    enum class GifDisposal : uint8_t { Unspecified = 0, Keep = 1, Background = 2, Previous = 3 };

    struct GifFrame {
        uint32_t left = 0;
        uint32_t top = 0;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t delayMs = 0;
        GifDisposal disposal = GifDisposal::Unspecified;
        std::optional<uint8_t> transparent;
        bool interlaced = false;
        size_t palette = 0;
        uint32_t colors = 0;
        size_t data = 0;
    };

    struct GifLayout {
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t plays = kGifPlaysForever;
        std::vector<GifFrame> frames;
    };

    bool isGifData(std::span<const uint8_t> bytes);

    std::optional<GifLayout> scanGif(std::span<const uint8_t> bytes);
}

#endif
