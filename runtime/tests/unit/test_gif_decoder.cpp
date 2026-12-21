#include "gif_builders.h"
#include "gif_fixtures.h"

#include "render/gif/gif_decoder.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct Rgba {
            uint8_t r, g, b, a;

            bool operator==(const Rgba &o) const = default;
        };

        const Rgba kClear{0, 0, 0, 0};

        Rgba opaque(const GifColor &c) {
            return Rgba{c[0], c[1], c[2], 255};
        }

        Rgba pixelAt(const std::vector<uint32_t> &rgba, size_t i) {
            Rgba p{};
            std::memcpy(&p, &rgba[i], sizeof(p));

            return p;
        }

        std::vector<Rgba> row(const GifDecoder &gif) {
            std::vector<Rgba> out;
            for (size_t i = 0; i < gif.pixels().size(); ++i) out.push_back(pixelAt(gif.pixels(), i));

            return out;
        }

        std::vector<uint8_t> noisyIndices(size_t count) {
            std::mt19937 rng(7);
            std::vector<uint8_t> indices(count);
            for (uint8_t &i: indices) i = uint8_t(rng() % 7 == 0 ? rng() % 256 : rng() % 3);

            return indices;
        }

        std::vector<GifColor> fullPalette() {
            std::vector<GifColor> palette(256);
            for (size_t i = 0; i < palette.size(); ++i)
                palette[i] = GifColor{uint8_t(i), uint8_t(255 - i), uint8_t(i / 2)};

            return palette;
        }

        std::string withScreenSize(std::string gif, uint16_t width, uint16_t height) {
            gif[6] = char(width & 0xFF);
            gif[7] = char(width >> 8);
            gif[8] = char(height & 0xFF);
            gif[9] = char(height >> 8);

            return gif;
        }
    }

    TEST_CASE("gif decoder: the LZW stream round-trips through a full 12-bit table") {
        const std::vector<uint8_t> indices = noisyIndices(200 * 100);
        const std::vector<GifColor> palette = fullPalette();

        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(buildGif(200, 100, palette, {GifFrameSpec{0, 0, 200, 100, indices}}))));
        REQUIRE(gif.seek(0));
        CHECK(gif.width() == 200u);
        CHECK(gif.height() == 100u);
        for (size_t i = 0; i < indices.size(); ++i) REQUIRE(pixelAt(gif.pixels(), i) == opaque(palette[indices[i]]));
    }

    TEST_CASE("gif decoder: frames composite over the previous ones with transparency and every disposal") {
        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(disposalGif())));
        REQUIRE(gif.frameCount() == 4);

        REQUIRE(gif.seek(0));
        CHECK(row(gif) == std::vector<Rgba>{opaque(kGifRed), opaque(kGifRed), opaque(kGifRed), opaque(kGifRed)});

        REQUIRE(gif.seek(1));
        CHECK(row(gif) == std::vector<Rgba>{opaque(kGifRed), opaque(kGifGreen), opaque(kGifRed), opaque(kGifRed)});

        REQUIRE(gif.seek(2));
        CHECK(row(gif) == std::vector<Rgba>{opaque(kGifRed), kClear, kClear, opaque(kGifBlue)});

        REQUIRE(gif.seek(3));
        CHECK(row(gif) == std::vector<Rgba>{opaque(kGifWhite), kClear, kClear, opaque(kGifRed)});

        const size_t composited = gif.framesComposited();
        REQUIRE(gif.seek(1));
        CHECK(row(gif) == std::vector<Rgba>{opaque(kGifRed), opaque(kGifGreen), opaque(kGifRed), opaque(kGifRed)});
        CHECK(gif.framesComposited() == composited + 2);
        CHECK(gif.currentFrame() == 1);
    }

    TEST_CASE("gif decoder: interlaced rows land where they belong") {
        std::vector<uint8_t> indices;
        for (uint8_t y = 0; y < 10; ++y) indices.push_back(y % 4);

        GifFrameSpec frame{0, 0, 1, 10, indices};
        frame.interlaced = true;
        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(buildGif(1, 10, kGifPalette, {frame}))));
        REQUIRE(gif.seek(0));
        for (size_t y = 0; y < indices.size(); ++y) CHECK(pixelAt(gif.pixels(), y) == opaque(kGifPalette[indices[y]]));
    }

    TEST_CASE("gif decoder: authored delays are honoured and a zero delay plays as 100 ms") {
        CHECK(gifFrameDelayMs(0) == 100u);
        CHECK(gifFrameDelayMs(10) == 10u);
        CHECK(gifFrameDelayMs(20) == 20u);

        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(countingGif({0, 1, 2, 7}))));
        CHECK(gif.frameDelaysMs() == std::vector<uint32_t>{100, 10, 20, 70});
    }

    TEST_CASE("gif decoder: the NETSCAPE loop count sets how many times the animation plays") {
        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(countingGif({5, 5}))));
        CHECK(gif.plays() == kGifPlaysForever);
        REQUIRE(gif.open(gifBytes(countingGif({5, 5}, 0))));
        CHECK(gif.plays() == kGifPlaysForever);
        REQUIRE(gif.open(gifBytes(countingGif({5, 5}, 2))));
        CHECK(gif.plays() == 3u);
    }

    TEST_CASE("gif decoder: garbage and an oversized screen are rejected") {
        GifDecoder gif;
        CHECK_FALSE(gif.open({}));
        CHECK_FALSE(gif.open(gifBytes("GIF89a")));
        CHECK_FALSE(gif.open(gifBytes("\x89PNG\r\n\x1a\n")));
        CHECK_FALSE(gif.open(gifBytes(withScreenSize(countingGif({5}), 0x7FFF, 0x7FFF))));
    }

    TEST_CASE("gif decoder: a truncated file keeps its whole frames") {
        const std::string whole = countingGif({5, 5, 5});
        const size_t lastFrame = whole.rfind("\x21\xF9\x04");
        GifDecoder gif;
        REQUIRE(gif.open(gifBytes(whole.substr(0, lastFrame + 21))));
        CHECK(gif.frameCount() == 3);
        CHECK(gif.seek(2));
        REQUIRE(gif.open(gifBytes(whole.substr(0, lastFrame))));
        CHECK(gif.frameCount() == 2);
    }
}
