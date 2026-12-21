#ifndef CREACT_RENDER_GIF_GIF_DECODER_H
#define CREACT_RENDER_GIF_GIF_DECODER_H

#include "render/gif/gif_scan.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace creact {
    constexpr uint32_t kGifUnspecifiedDelayMs = 100;

    bool hasGifExtension(std::string_view asset);

    uint32_t gifFrameDelayMs(uint32_t encodedMs);

    class GifDecoder {
    public:
        bool open(std::vector<uint8_t> bytes);

        uint32_t width() const { return layout_.width; }

        uint32_t height() const { return layout_.height; }

        size_t frameCount() const { return layout_.frames.size(); }

        std::vector<uint32_t> frameDelaysMs() const;

        uint32_t plays() const { return layout_.plays; }

        bool seek(size_t frame);

        std::optional<size_t> currentFrame() const { return current_; }

        size_t framesComposited() const { return composited_; }

        const std::vector<uint32_t> &pixels() const { return canvas_; }

    private:
        void rewind();

        void composite(size_t frame);

        void dispose(const GifFrame &frame);

        void clearFrameArea(const GifFrame &frame);

        void gatherCodes(size_t pos);

        void draw(const GifFrame &frame);

        bool insideCanvas(uint32_t x, uint32_t y) const { return x < layout_.width && y < layout_.height; }

        std::vector<uint8_t> bytes_;
        GifLayout layout_;
        std::vector<uint32_t> canvas_;
        std::vector<uint32_t> saved_;
        std::vector<uint8_t> indices_;
        std::vector<uint8_t> codes_;
        std::optional<size_t> current_;
        size_t composited_ = 0;
    };
}

#endif
