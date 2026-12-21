#include "gif_builders.h"
#include "memory_host.h"

#include "render/generated_images.h"
#include "render/gif/gif_animations.h"
#include "render/image_decode.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr float kNoFrameDue = std::numeric_limits<float>::infinity();

        struct Invalidations {
            std::vector<std::string> assets;

            GifAnimations::InvalidateTexture callback() {
                return [this](const std::string &asset) { assets.push_back(asset); };
            }
        };

        PrimitiveNode imageNode(const std::string &asset, float w = 16.0f, float h = 16.0f) {
            PrimitiveNode n;
            n.type = PrimitiveType::Image;
            n.editMedia().imageAsset = asset;
            n.layout.w = w;
            n.layout.h = h;

            return n;
        }
    }

    TEST_CASE("gif animations: frames are published at their deadlines and replace the texture in place") {
        const size_t imagesBefore = generatedImageCount();
        MemoryAssets assets({{"spin.gif", countingGif({5, 20, 10})}});
        PrimitiveNode node = imageNode("spin.gif");
        Invalidations invalidated;
        {
            GifAnimations gifs;
            gifs.track(&node);
            CHECK(gifs.secondsUntilNextFrame(0.0) == kNoFrameDue);

            CHECK(gifs.update(1000.0, &assets, invalidated.callback()));
            REQUIRE_FALSE(node.media().gif.asset.empty());
            CHECK(isGeneratedImage(node.media().gif.asset));
            CHECK(generatedImageCount() == imagesBefore + 1);
            CHECK(gifs.framesShown() == 1);
            CHECK(invalidated.assets.empty());
            CHECK(gifs.secondsUntilNextFrame(1000.0) == doctest::Approx(0.05f));
            CHECK(gifs.secondsUntilNextFrame(1030.0) == doctest::Approx(0.02f));
            const std::string asset = node.media().gif.asset;

            CHECK_FALSE(gifs.update(1049.0, &assets, invalidated.callback()));
            CHECK(gifs.framesShown() == 1);

            CHECK(gifs.update(1050.0, &assets, invalidated.callback()));
            CHECK(gifs.framesShown() == 2);
            CHECK(node.media().gif.asset == asset);
            REQUIRE(invalidated.assets.size() == 1);
            CHECK(invalidated.assets[0] == asset);
            CHECK(gifs.secondsUntilNextFrame(1050.0) == doctest::Approx(0.2f));
            const DecodedImage second = copyGeneratedImage(asset);
            REQUIRE(second);
            CHECK(second.pixels.get()[1] == 255);

            CHECK(gifs.update(1350.0, &assets, invalidated.callback()));
            CHECK(copyGeneratedImage(asset).pixels.get()[0] == 255);
            CHECK(gifs.secondsUntilNextFrame(1350.0) == doctest::Approx(0.05f));
        }

        CHECK(generatedImageCount() == imagesBefore);
    }

    TEST_CASE("gif animations: nodes showing one gif share a clip; switching away releases it") {
        const size_t imagesBefore = generatedImageCount();
        MemoryAssets assets({{"a.gif", countingGif({5, 5})}, {"b.png", "not read"}});
        PrimitiveNode first = imageNode("a.gif");
        PrimitiveNode second = imageNode("a.gif");
        Invalidations invalidated;
        GifAnimations gifs;
        gifs.track(&first);
        gifs.track(&second);
        gifs.update(0.0, &assets, invalidated.callback());
        CHECK(gifs.clipCount() == 1);
        CHECK(first.media().gif.asset == second.media().gif.asset);
        CHECK(generatedImageCount() == imagesBefore + 1);

        const std::string asset = first.media().gif.asset;
        first.editMedia().imageAsset = "b.png";
        CHECK(gifs.update(1.0, &assets, invalidated.callback()));
        CHECK(first.media().gif.asset.empty());
        CHECK(second.media().gif.asset == asset);
        CHECK(gifs.clipCount() == 1);

        gifs.forget(&second);
        CHECK(second.media().gif.asset.empty());
        CHECK(gifs.clipCount() == 0);
        CHECK(generatedImageCount() == imagesBefore);
        CHECK(invalidated.assets.empty());
        gifs.update(2.0, &assets, invalidated.callback());
        REQUIRE(invalidated.assets.size() == 1);
        CHECK(invalidated.assets[0] == asset);
        CHECK(gifs.trackedCount() == 1);
    }

    TEST_CASE("gif animations: a single-frame, unreadable or missing gif stays on the still image path") {
        MemoryAssets assets({{"one.gif", countingGif({5})}, {"bad.gif", "GIF89a nonsense"}});
        PrimitiveNode still = imageNode("one.gif");
        PrimitiveNode bad = imageNode("bad.gif");
        PrimitiveNode missing = imageNode("missing.gif");
        GifAnimations gifs;
        gifs.track(&still);
        gifs.track(&bad);
        gifs.track(&missing);
        CHECK_FALSE(gifs.update(0.0, &assets, {}));
        CHECK(gifs.clipCount() == 0);
        CHECK(still.media().gif.asset.empty());
        CHECK(bad.media().gif.asset.empty());
        CHECK(missing.media().gif.asset.empty());
        CHECK(gifs.secondsUntilNextFrame(0.0) == kNoFrameDue);
    }

    TEST_CASE("gif animations: only image nodes are tracked") {
        PrimitiveNode image = imageNode("a.gif");
        PrimitiveNode box;
        GifAnimations gifs;
        gifs.track(&image);
        gifs.track(&box);
        CHECK(gifs.trackedCount() == 1);
    }

    TEST_CASE("gif animations: a gif with no area is not decoded and owes no frames") {
        MemoryAssets assets({{"a.gif", countingGif({5, 5})}});
        PrimitiveNode node = imageNode("a.gif", 0.0f, 16.0f);
        GifAnimations gifs;
        gifs.track(&node);
        CHECK_FALSE(gifs.update(0.0, &assets, {}));
        CHECK(gifs.clipCount() == 1);
        CHECK(gifs.framesShown() == 0);
        CHECK(node.media().gif.asset.empty());
        CHECK(gifs.secondsUntilNextFrame(0.0) == kNoFrameDue);

        node.layout.w = 16.0f;
        CHECK(gifs.update(5000.0, &assets, {}));
        CHECK(gifs.framesShown() == 1);
        CHECK(gifs.secondsUntilNextFrame(5000.0) == doctest::Approx(0.05f));
    }

    TEST_CASE("gif animations: a long stall resumes at the next frame instead of decoding the backlog") {
        MemoryAssets assets({{"long.gif", countingGif(std::vector<uint16_t>(40, 5))}});
        PrimitiveNode node = imageNode("long.gif");
        GifAnimations gifs;
        gifs.track(&node);
        gifs.update(0.0, &assets, {});
        gifs.update(160.0, &assets, {});
        CHECK(gifs.framesComposited() == 4);

        gifs.update(1150.0, &assets, {});
        CHECK(gifs.framesComposited() == 5);
        CHECK(gifs.secondsUntilNextFrame(1150.0) == doctest::Approx(0.05f));
        gifs.update(1200.0, &assets, {});
        CHECK(gifs.framesComposited() == 6);
    }

    TEST_CASE("gif animations: a finite loop count stops on the last frame and asks for no more frames") {
        MemoryAssets assets({{"once.gif", countingGif({5, 5}, 1)}});
        PrimitiveNode node = imageNode("once.gif");
        GifAnimations gifs;
        gifs.track(&node);
        gifs.update(0.0, &assets, {});
        gifs.update(50.0, &assets, {});
        CHECK(gifs.secondsUntilNextFrame(50.0) == doctest::Approx(0.05f));
        gifs.update(100.0, &assets, {});
        gifs.update(150.0, &assets, {});
        CHECK(gifs.framesShown() == 4);
        CHECK(gifs.secondsUntilNextFrame(150.0) == kNoFrameDue);
        CHECK_FALSE(gifs.update(10000.0, &assets, {}));
        CHECK(gifs.framesShown() == 4);
    }

    TEST_CASE("gif animations: reloading the source decodes the file again") {
        MemoryAssets assets({{"a.gif", countingGif({5, 5})}});
        PrimitiveNode node = imageNode("a.gif");
        Invalidations invalidated;
        GifAnimations gifs;
        gifs.track(&node);
        gifs.update(0.0, &assets, invalidated.callback());
        const std::string asset = node.media().gif.asset;
        gifs.reload("other.gif");
        CHECK(gifs.clipCount() == 1);

        gifs.reload("a.gif");
        CHECK(gifs.clipCount() == 0);
        CHECK(gifs.update(10.0, &assets, invalidated.callback()));
        CHECK(gifs.clipCount() == 1);
        CHECK(node.media().gif.asset != asset);
        REQUIRE(invalidated.assets.size() == 1);
        CHECK(invalidated.assets[0] == asset);
    }
}
