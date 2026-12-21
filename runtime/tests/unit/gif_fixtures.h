#ifndef CREACT_TESTS_UNIT_GIF_FIXTURES_H
#define CREACT_TESTS_UNIT_GIF_FIXTURES_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    using GifColor = std::array<uint8_t, 3>;

    struct GifFrameSpec {
        uint16_t left = 0;
        uint16_t top = 0;
        uint16_t width = 0;
        uint16_t height = 0;
        std::vector<uint8_t> indices;
        uint16_t delayCs = 10;
        uint8_t disposal = 1;
        int transparent = -1;
        bool interlaced = false;
    };

    class GifBits {
    public:
        void write(uint32_t code, uint32_t size) {
            acc_ |= code << bits_;
            bits_ += size;
            while (bits_ >= 8) {
                bytes.push_back(uint8_t(acc_ & 0xFF));
                acc_ >>= 8;
                bits_ -= 8;
            }
        }

        void flush() {
            if (bits_ > 0) bytes.push_back(uint8_t(acc_ & 0xFF));
            acc_ = 0;
            bits_ = 0;
        }

        std::vector<uint8_t> bytes;

    private:
        uint32_t acc_ = 0;
        uint32_t bits_ = 0;
    };

    class GifLzwEncoder {
    public:
        explicit GifLzwEncoder(uint32_t minCodeSize) : minCodeSize_(minCodeSize) {}

        std::vector<uint8_t> encode(const std::vector<uint8_t> &indices) {
            const uint32_t clear = 1u << minCodeSize_;
            reset();
            out_.write(clear, size_);
            int w = -1;
            for (const uint8_t c: indices) {
                if (w < 0) {
                    w = c;
                    continue;
                }

                const auto key = std::make_pair(w, c);
                const auto it = table_.find(key);
                if (it != table_.end()) {
                    w = it->second;
                    continue;
                }

                emit(uint32_t(w));
                if (next_ < 4096) {
                    table_[key] = int(next_++);
                } else {
                    out_.write(clear, size_);
                    reset();
                }

                w = c;
            }

            if (w >= 0) emit(uint32_t(w));
            out_.write(clear + 1, size_);
            out_.flush();

            return out_.bytes;
        }

    private:
        void reset() {
            table_.clear();
            size_ = minCodeSize_ + 1;
            next_ = (1u << minCodeSize_) + 2;
        }

        void emit(uint32_t code) {
            out_.write(code, size_);
            if (next_ > (1u << size_) - 1 && size_ < 12) ++size_;
        }

        uint32_t minCodeSize_;
        uint32_t size_ = 0;
        uint32_t next_ = 0;
        std::map<std::pair<int, int>, int> table_;
        GifBits out_;
    };

    inline void putU16(std::string &s, uint32_t v) {
        s.push_back(char(v & 0xFF));
        s.push_back(char((v >> 8) & 0xFF));
    }

    inline void putSubBlocks(std::string &s, const std::vector<uint8_t> &data) {
        for (size_t i = 0; i < data.size(); i += 255) {
            const size_t n = std::min<size_t>(255, data.size() - i);
            s.push_back(char(n));
            s.append(reinterpret_cast<const char *>(data.data() + i), n);
        }
        s.push_back('\0');
    }

    inline uint32_t paletteBits(size_t colors) {
        uint32_t bits = 1;
        while ((1u << bits) < colors) ++bits;

        return bits;
    }

    inline std::vector<uint8_t> interlaceOrder(const std::vector<uint8_t> &rows, uint16_t width, uint16_t height) {
        std::vector<uint8_t> out;
        constexpr int kStart[4] = {0, 4, 2, 1};
        constexpr int kStep[4] = {8, 8, 4, 2};
        for (int pass = 0; pass < 4; ++pass) {
            for (int y = kStart[pass]; y < height; y += kStep[pass]) {
                out.insert(out.end(), rows.begin() + size_t(y) * width, rows.begin() + size_t(y + 1) * width);
            }
        }

        return out;
    }

    inline std::string buildGif(uint16_t width, uint16_t height, const std::vector<GifColor> &palette,
                                const std::vector<GifFrameSpec> &frames, int loops = -1) {
        const uint32_t bits = paletteBits(palette.size());
        std::string s = "GIF89a";
        putU16(s, width);
        putU16(s, height);
        s.push_back(char(0x80 | (bits - 1)));
        s.push_back('\0');
        s.push_back('\0');
        for (uint32_t i = 0; i < (1u << bits); ++i) {
            const GifColor c = i < palette.size() ? palette[i] : GifColor{0, 0, 0};
            s.append(reinterpret_cast<const char *>(c.data()), 3);
        }

        if (loops >= 0) {
            s += "\x21\xFF\x0BNETSCAPE2.0\x03\x01";
            putU16(s, uint32_t(loops));
            s.push_back('\0');
        }

        for (const GifFrameSpec &f: frames) {
            s += "\x21\xF9\x04";
            s.push_back(char((f.disposal << 2) | (f.transparent >= 0 ? 1 : 0)));
            putU16(s, f.delayCs);
            s.push_back(char(f.transparent >= 0 ? f.transparent : 0));
            s.push_back('\0');
            s.push_back(',');
            putU16(s, f.left);
            putU16(s, f.top);
            putU16(s, f.width);
            putU16(s, f.height);
            s.push_back(char(f.interlaced ? 0x40 : 0x00));
            const uint32_t minCodeSize = std::max<uint32_t>(2, bits);
            s.push_back(char(minCodeSize));
            const std::vector<uint8_t> order = f.interlaced ? interlaceOrder(f.indices, f.width, f.height) : f.indices;
            putSubBlocks(s, GifLzwEncoder(minCodeSize).encode(order));
        }

        s.push_back(';');

        return s;
    }

    inline std::vector<uint8_t> gifBytes(const std::string &s) {
        return std::vector<uint8_t>(s.begin(), s.end());
    }
}

#endif
