#include "gif_fixtures.h"
#include "memory_host.h"

#include "render/generated_images.h"
#include "render/image_decode.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        std::string gifWithoutScreenSize() {
            const std::vector<GifColor> palette = {{0, 0, 0}, {255, 255, 255}};
            const GifFrameSpec frame{2, 1, 3, 2, std::vector<uint8_t>(6, 1)};

            return buildGif(0, 0, palette, {frame});
        }
    }

    TEST_CASE("image probe: a generated image reports its published size") {
        const std::string asset = creact::newGeneratedImageName("probe");
        creact::publishGeneratedImage(asset, 7, 3, std::vector<uint32_t>(21, 0xFFFFFFFFu));
        const MemoryAssets none(std::map<std::string, std::string>{});

        const creact::ImageSize size = creact::probeImageSize(none, asset);
        CHECK(size.width == 7u);
        CHECK(size.height == 3u);

        creact::releaseGeneratedImage(asset);
        CHECK_FALSE(creact::probeImageSize(none, asset));
    }

    TEST_CASE("image probe: a gif without a screen size takes the canvas its frames cover") {
        const MemoryAssets assets({{"frames.gif", gifWithoutScreenSize()}});

        const creact::ImageSize size = creact::probeImageSize(assets, "frames.gif");
        CHECK(size.width == 5u);
        CHECK(size.height == 3u);
    }

    TEST_CASE("image probe: missing and unreadable assets give an empty size") {
        const MemoryAssets assets({{"junk.png", "not an image"}, {"cut.gif", "GIF89a"}});

        CHECK_FALSE(creact::probeImageSize(assets, "missing.png"));
        CHECK_FALSE(creact::probeImageSize(assets, "junk.png"));
        CHECK_FALSE(creact::probeImageSize(assets, "cut.gif"));
    }
}
