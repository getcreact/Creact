#ifndef CREACT_TESTS_UNIT_IMAGE_BUILDERS_H
#define CREACT_TESTS_UNIT_IMAGE_BUILDERS_H

#include "gif_fixtures.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    inline void putLittleEndian(std::string &out, uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) out.push_back(char((value >> (8 * i)) & 0xFF));
    }

    inline void putBigEndian(std::string &out, uint32_t value) {
        for (int i = 3; i >= 0; --i) out.push_back(char((value >> (8 * i)) & 0xFF));
    }

    inline std::string bmp(uint32_t w, uint32_t h) {
        const uint32_t stride = (w * 3 + 3) & ~3u;
        const uint32_t pixels = stride * h;
        std::string out = "BM";
        putLittleEndian(out, 54 + pixels, 4);
        putLittleEndian(out, 0, 4);
        putLittleEndian(out, 54, 4);
        putLittleEndian(out, 40, 4);
        putLittleEndian(out, w, 4);
        putLittleEndian(out, h, 4);
        putLittleEndian(out, 1, 2);
        putLittleEndian(out, 24, 2);
        putLittleEndian(out, 0, 4);
        putLittleEndian(out, pixels, 4);
        putLittleEndian(out, 2835, 4);
        putLittleEndian(out, 2835, 4);
        putLittleEndian(out, 0, 4);
        putLittleEndian(out, 0, 4);
        out.append(pixels, char(0x80));

        return out;
    }

    inline std::string pngHeader(uint32_t w, uint32_t h) {
        std::string out("\x89PNG\r\n\x1a\n", 8);
        putBigEndian(out, 13);
        out += "IHDR";
        putBigEndian(out, w);
        putBigEndian(out, h);
        out.push_back(8);
        out.push_back(6);
        out.push_back(0);
        out.push_back(0);
        out.push_back(0);
        putBigEndian(out, 0);
        putBigEndian(out, 0);
        out += "IDAT";
        putBigEndian(out, 0);

        return out;
    }

    inline std::string singleFrameGif(uint16_t w, uint16_t h) {
        const std::vector<GifColor> palette{{255, 0, 0}, {0, 255, 0}};
        const GifFrameSpec frame{0, 0, w, h, std::vector<uint8_t>(size_t(w) * h, 0), 10, 1};

        return buildGif(w, h, palette, {frame});
    }
}

#endif
