#include "render/gif/gif_scan.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace creact {
    namespace {
        constexpr size_t kHeaderBytes = 13;
        constexpr size_t kImageDescriptorBytes = 9;
        constexpr uint8_t kExtensionIntroducer = 0x21;
        constexpr uint8_t kImageSeparator = 0x2C;
        constexpr uint8_t kTrailer = 0x3B;
        constexpr uint8_t kGraphicControlLabel = 0xF9;
        constexpr uint8_t kApplicationLabel = 0xFF;
        constexpr size_t kApplicationIdBytes = 11;

        uint32_t readU16(std::span<const uint8_t> b, size_t pos) {
            return uint32_t(b[pos]) | (uint32_t(b[pos + 1]) << 8);
        }

        uint32_t paletteColors(uint8_t flags) {
            return 2u << (flags & 7);
        }

        bool isLoopingApplication(const uint8_t *id) {
            return std::memcmp(id, "NETSCAPE2.0", kApplicationIdBytes) == 0 ||
                   std::memcmp(id, "ANIMEXTS1.0", kApplicationIdBytes) == 0;
        }

        struct Control {
            uint32_t delayMs = 0;
            GifDisposal disposal = GifDisposal::Unspecified;
            std::optional<uint8_t> transparent;
        };

        class GifScanner {
        public:
            explicit GifScanner(std::span<const uint8_t> bytes) : bytes_(bytes) {}

            std::optional<GifLayout> scan() {
                if (bytes_.size() < kHeaderBytes) return std::nullopt;

                layout_.width = readU16(bytes_, 6);
                layout_.height = readU16(bytes_, 8);
                size_t pos = kHeaderBytes;
                if (!readGlobalPalette(pos)) return std::nullopt;

                readBlocks(pos);
                if (layout_.frames.empty()) return std::nullopt;

                if (layout_.width == 0 || layout_.height == 0) fitCanvasToFrames();
                if (!withinLimits()) return std::nullopt;

                return std::move(layout_);
            }

        private:
            bool readGlobalPalette(size_t &pos) {
                const uint8_t flags = bytes_[10];
                if (!(flags & 0x80)) return true;

                globalPalette_ = pos;
                globalColors_ = paletteColors(flags);
                pos += size_t(globalColors_) * 3;

                return pos <= bytes_.size();
            }

            void readBlocks(size_t pos) {
                Control control;
                while (pos < bytes_.size()) {
                    const uint8_t tag = bytes_[pos++];
                    if (tag == kTrailer) return;

                    if (tag == kExtensionIntroducer) {
                        if (!scanExtension(pos, control)) return;

                        continue;
                    }

                    if (tag != kImageSeparator || !scanImage(pos, control)) return;
                }
            }

            void fitCanvasToFrames() {
                for (const GifFrame &f: layout_.frames) {
                    layout_.width = std::max(layout_.width, f.left + f.width);
                    layout_.height = std::max(layout_.height, f.top + f.height);
                }
            }

            bool withinLimits() const {
                const uint32_t w = layout_.width;
                const uint32_t h = layout_.height;
                if (w == 0 || h == 0 || w > kMaxGifSide || h > kMaxGifSide) return false;

                return uint64_t(w) * h <= kMaxGifPixels;
            }

            bool scanExtension(size_t &pos, Control &control) {
                if (pos >= bytes_.size()) return false;

                const uint8_t label = bytes_[pos++];
                if (label == kGraphicControlLabel && pos + 5 <= bytes_.size() && bytes_[pos] >= 4) {
                    const uint8_t packed = bytes_[pos + 1];
                    control.delayMs = readU16(bytes_, pos + 2) * 10;
                    control.disposal = static_cast<GifDisposal>((packed >> 2) & 7);
                    control.transparent = (packed & 1) ? std::optional<uint8_t>(bytes_[pos + 4]) : std::nullopt;
                } else if (label == kApplicationLabel) {
                    readLoopCount(pos);
                }

                return skipSubBlocks(pos);
            }

            void readLoopCount(size_t pos) {
                if (pos + 1 + kApplicationIdBytes > bytes_.size() || bytes_[pos] != kApplicationIdBytes) return;
                if (!isLoopingApplication(bytes_.data() + pos + 1)) return;

                const size_t sub = pos + 1 + kApplicationIdBytes;
                if (sub + 4 > bytes_.size() || bytes_[sub] < 3 || (bytes_[sub + 1] & 7) != 1) return;

                const uint32_t loops = readU16(bytes_, sub + 2);
                layout_.plays = loops == 0 ? kGifPlaysForever : loops + 1;
            }

            bool scanImage(size_t &pos, Control &control) {
                if (pos + kImageDescriptorBytes > bytes_.size()) return false;

                GifFrame f;
                f.left = readU16(bytes_, pos);
                f.top = readU16(bytes_, pos + 2);
                f.width = readU16(bytes_, pos + 4);
                f.height = readU16(bytes_, pos + 6);
                const uint8_t flags = bytes_[pos + 8];
                pos += kImageDescriptorBytes;
                f.interlaced = (flags & 0x40) != 0;
                if (!readFramePalette(pos, flags, f) || pos >= bytes_.size()) return false;

                f.data = pos++;
                const bool complete = skipSubBlocks(pos);
                f.delayMs = control.delayMs;
                f.disposal = control.disposal;
                f.transparent = control.transparent;
                control = Control{};
                if (f.colors > 0) layout_.frames.push_back(f);

                return complete;
            }

            bool readFramePalette(size_t &pos, uint8_t flags, GifFrame &f) const {
                if (!(flags & 0x80)) {
                    f.palette = globalPalette_;
                    f.colors = globalColors_;

                    return true;
                }

                f.palette = pos;
                f.colors = paletteColors(flags);
                pos += size_t(f.colors) * 3;

                return pos <= bytes_.size();
            }

            bool skipSubBlocks(size_t &pos) const {
                while (pos < bytes_.size()) {
                    const size_t length = bytes_[pos++];
                    if (length == 0) return true;

                    pos += length;
                }

                return false;
            }

            std::span<const uint8_t> bytes_;
            GifLayout layout_;
            size_t globalPalette_ = 0;
            uint32_t globalColors_ = 0;
        };
    }

    bool isGifData(std::span<const uint8_t> bytes) {
        if (bytes.size() < 6) return false;

        return std::memcmp(bytes.data(), "GIF87a", 6) == 0 || std::memcmp(bytes.data(), "GIF89a", 6) == 0;
    }

    std::optional<GifLayout> scanGif(std::span<const uint8_t> bytes) {
        if (!isGifData(bytes)) return std::nullopt;

        return GifScanner(bytes).scan();
    }
}
