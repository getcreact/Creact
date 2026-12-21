#include "render/gif/gif_decoder.h"

#include "core/ascii.h"
#include "render/gif/gif_lzw.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace creact {
    namespace {
        uint32_t packRgb(const uint8_t *rgb) {
            const uint8_t bytes[4] = {rgb[0], rgb[1], rgb[2], 255};
            uint32_t packed = 0;
            std::memcpy(&packed, bytes, sizeof(packed));

            return packed;
        }

        uint32_t interlacedRow(uint32_t row, uint32_t height) {
            constexpr uint32_t kStart[4] = {0, 4, 2, 1};
            constexpr uint32_t kStep[4] = {8, 8, 4, 2};
            for (int pass = 0; pass < 4; ++pass) {
                const uint32_t rows = height > kStart[pass] ? (height - kStart[pass] + kStep[pass] - 1) / kStep[pass]
                                                            : 0;
                if (row < rows) return kStart[pass] + row * kStep[pass];

                row -= rows;
            }

            return height;
        }
    }

    bool hasGifExtension(std::string_view asset) {
        constexpr std::string_view kExtension = ".gif";

        return asset.size() > kExtension.size() &&
               asciiIEquals(asset.substr(asset.size() - kExtension.size()), kExtension);
    }

    uint32_t gifFrameDelayMs(uint32_t encodedMs) {
        return encodedMs == 0 ? kGifUnspecifiedDelayMs : encodedMs;
    }

    bool GifDecoder::open(std::vector<uint8_t> bytes) {
        bytes_ = std::move(bytes);
        layout_ = GifLayout{};
        canvas_.clear();
        saved_.clear();
        current_.reset();
        composited_ = 0;
        std::optional<GifLayout> layout = scanGif(bytes_);
        if (!layout) {
            bytes_.clear();

            return false;
        }

        layout_ = std::move(*layout);
        canvas_.assign(size_t(layout_.width) * layout_.height, 0u);

        return true;
    }

    std::vector<uint32_t> GifDecoder::frameDelaysMs() const {
        std::vector<uint32_t> delays;
        delays.reserve(layout_.frames.size());
        for (const GifFrame &f: layout_.frames) delays.push_back(gifFrameDelayMs(f.delayMs));

        return delays;
    }

    bool GifDecoder::seek(size_t frame) {
        if (frame >= layout_.frames.size()) return false;
        if (current_ == frame) return true;

        if (!current_ || frame < *current_) rewind();
        for (size_t i = current_ ? *current_ + 1 : 0; i <= frame; ++i) composite(i);

        return true;
    }

    void GifDecoder::rewind() {
        std::fill(canvas_.begin(), canvas_.end(), 0u);
        saved_.clear();
        current_.reset();
    }

    void GifDecoder::composite(size_t index) {
        if (current_) dispose(layout_.frames[*current_]);

        const GifFrame &f = layout_.frames[index];
        if (f.disposal == GifDisposal::Previous) saved_ = canvas_;
        draw(f);
        current_ = index;
        ++composited_;
    }

    void GifDecoder::dispose(const GifFrame &f) {
        if (f.disposal == GifDisposal::Previous && saved_.size() == canvas_.size()) {
            canvas_.swap(saved_);

            return;
        }

        if (f.disposal == GifDisposal::Background || f.disposal == GifDisposal::Previous) clearFrameArea(f);
    }

    void GifDecoder::clearFrameArea(const GifFrame &f) {
        const uint32_t x0 = std::min(f.left, layout_.width);
        const uint32_t x1 = std::min(f.left + f.width, layout_.width);
        const uint32_t y1 = std::min(f.top + f.height, layout_.height);
        for (uint32_t y = std::min(f.top, layout_.height); y < y1; ++y) {
            uint32_t *row = canvas_.data() + size_t(y) * layout_.width;
            std::fill(row + x0, row + x1, 0u);
        }
    }

    void GifDecoder::gatherCodes(size_t pos) {
        codes_.clear();
        while (pos < bytes_.size()) {
            const size_t length = bytes_[pos++];
            if (length == 0) return;

            const size_t take = std::min(length, bytes_.size() - pos);
            codes_.insert(codes_.end(), bytes_.begin() + pos, bytes_.begin() + pos + take);
            pos += take;
        }
    }

    void GifDecoder::draw(const GifFrame &f) {
        const size_t area = size_t(f.width) * f.height;
        if (area == 0) return;

        gatherCodes(f.data + 1);
        indices_.resize(area);
        const size_t decoded = decodeGifLzw(codes_, bytes_[f.data], indices_);
        uint32_t colors[256] = {};
        const uint32_t count = std::min<uint32_t>(f.colors, 256);
        for (uint32_t c = 0; c < count; ++c) colors[c] = packRgb(bytes_.data() + f.palette + size_t(c) * 3);

        size_t i = 0;
        for (uint32_t row = 0; row < f.height && i < decoded; ++row) {
            const uint32_t y = f.top + (f.interlaced ? interlacedRow(row, f.height) : row);
            for (uint32_t col = 0; col < f.width && i < decoded; ++col, ++i) {
                const uint8_t index = indices_[i];
                const uint32_t x = f.left + col;
                if (f.transparent == index || index >= count || !insideCanvas(x, y)) continue;

                canvas_[size_t(y) * layout_.width + x] = colors[index];
            }
        }
    }
}
