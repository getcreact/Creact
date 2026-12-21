#include "gif_builders.h"
#include "gif_fixtures.h"
#include "memory_host.h"

#include "render/gif/gif_decoder.h"
#include "render/gif/gif_scan.h"
#include "render/image_decode.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("gif files: a scan lists each frame's rectangle, delay and disposal and the loop count") {
        const GifFrameSpec frame{1, 0, 2, 1, {1, 3}, 7, 2};
        const std::optional<GifLayout> layout = scanGif(gifBytes(buildGif(4, 1, kGifPalette, {frame}, 2)));
        REQUIRE(layout);
        CHECK(layout->width == 4u);
        CHECK(layout->height == 1u);
        CHECK(layout->plays == 3u);
        REQUIRE(layout->frames.size() == 1);
        CHECK(layout->frames[0].left == 1u);
        CHECK(layout->frames[0].width == 2u);
        CHECK(layout->frames[0].delayMs == 70u);
        CHECK(layout->frames[0].disposal == creact::GifDisposal::Background);
        CHECK(layout->frames[0].colors == 4u);
    }

    TEST_CASE("gif files: a screen over the side or pixel limit has no layout and probes as no size") {
        const GifFrameSpec frame{0, 0, 2, 2, std::vector<uint8_t>(4, 0)};
        const auto side = uint16_t(kMaxGifSide);
        const std::string tooWide = buildGif(uint16_t(side + 1), 2, kGifPalette, {frame});
        const std::string tooManyPixels = buildGif(side, side, kGifPalette, {frame});
        CHECK_FALSE(scanGif(gifBytes(tooWide)));
        CHECK_FALSE(scanGif(gifBytes(tooManyPixels)));
        CHECK(scanGif(gifBytes(buildGif(4096, 4096, kGifPalette, {frame}))));

        MemoryAssets assets({{"huge.gif", tooManyPixels}});
        CHECK_FALSE(probeImageSize(assets, "huge.gif"));
    }

    TEST_CASE("gif files: a gif decodes to its first frame through the image decoder") {
        MemoryAssets assets({{"still.gif", disposalGif()}});
        const DecodedImage image = decodeImage(assets, "still.gif");
        REQUIRE(image);
        CHECK(image.width == 4u);
        CHECK(image.height == 1u);
        CHECK(image.pixels.get()[0] == 255);
        CHECK(image.pixels.get()[1] == 0);
        CHECK(image.pixels.get()[3] == 255);
    }

    TEST_CASE("gif files: only a name ending in .gif, in any case, counts as a gif") {
        CHECK(hasGifExtension("logo.GIF"));
        CHECK(hasGifExtension("logo.gif"));
        CHECK_FALSE(hasGifExtension("gif"));
        CHECK_FALSE(hasGifExtension("logo.png"));
    }
}
