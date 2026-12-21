#include "render/gif/gif_lzw.h"

#include <optional>

namespace creact {
    namespace {
        constexpr uint32_t kMaxLzwBits = 12;
        constexpr uint32_t kLzwTableSize = 1u << kMaxLzwBits;
        constexpr uint16_t kNoPrefix = 0xFFFF;

        class CodeReader {
        public:
            explicit CodeReader(std::span<const uint8_t> codes) : codes_(codes) {}

            std::optional<uint32_t> next(uint32_t size) {
                while (bits_ < size) {
                    if (pos_ >= codes_.size()) return std::nullopt;

                    acc_ |= uint32_t(codes_[pos_++]) << bits_;
                    bits_ += 8;
                }

                const uint32_t code = acc_ & ((1u << size) - 1u);
                acc_ >>= size;
                bits_ -= size;

                return code;
            }

        private:
            std::span<const uint8_t> codes_;
            size_t pos_ = 0;
            uint32_t acc_ = 0;
            uint32_t bits_ = 0;
        };

        struct LzwTable {
            uint16_t prefix[kLzwTableSize];
            uint8_t suffix[kLzwTableSize];
            uint8_t first[kLzwTableSize];
        };

        class LzwDecoder {
        public:
            LzwDecoder(uint32_t minCodeSize, std::span<uint8_t> out)
                : minCodeSize_(minCodeSize), clear_(1u << minCodeSize), end_(clear_ + 1), out_(out) {
                for (uint32_t i = 0; i < clear_; ++i) {
                    table_.prefix[i] = kNoPrefix;
                    table_.suffix[i] = uint8_t(i);
                    table_.first[i] = uint8_t(i);
                }

                reset();
            }

            size_t decode(std::span<const uint8_t> codes) {
                CodeReader reader(codes);
                while (written_ < out_.size()) {
                    const std::optional<uint32_t> code = reader.next(size_);
                    if (!code || !accept(*code)) break;
                }

                return written_;
            }

        private:
            void reset() {
                size_ = minCodeSize_ + 1;
                next_ = clear_ + 2;
                prev_ = kNoPrefix;
            }

            bool accept(uint32_t code) {
                if (code == clear_) {
                    reset();

                    return true;
                }

                if (code == end_) return false;

                if (prev_ == kNoPrefix) {
                    if (code >= clear_) return false;
                } else {
                    if (code > next_ || (code == next_ && next_ >= kLzwTableSize)) return false;

                    grow(code);
                }

                emit(code);
                prev_ = code;

                return true;
            }

            void grow(uint32_t code) {
                if (next_ >= kLzwTableSize) return;

                table_.prefix[next_] = uint16_t(prev_);
                table_.suffix[next_] = code == next_ ? table_.first[prev_] : table_.first[code];
                table_.first[next_] = table_.first[prev_];
                ++next_;
                if (next_ == (1u << size_) && size_ < kMaxLzwBits) ++size_;
            }

            void emit(uint32_t code) {
                uint8_t stack[kLzwTableSize];
                size_t depth = 0;
                while (code != kNoPrefix && depth < kLzwTableSize) {
                    stack[depth++] = table_.suffix[code];
                    code = table_.prefix[code];
                }

                while (depth > 0 && written_ < out_.size()) out_[written_++] = stack[--depth];
            }

            const uint32_t minCodeSize_;
            const uint32_t clear_;
            const uint32_t end_;
            std::span<uint8_t> out_;
            LzwTable table_;
            uint32_t size_ = 0;
            uint32_t next_ = 0;
            uint32_t prev_ = kNoPrefix;
            size_t written_ = 0;
        };
    }

    size_t decodeGifLzw(std::span<const uint8_t> codes, uint32_t minCodeSize, std::span<uint8_t> out) {
        if (minCodeSize < 1 || minCodeSize > 8 || out.empty()) return 0;

        return LzwDecoder(minCodeSize, out).decode(codes);
    }
}
