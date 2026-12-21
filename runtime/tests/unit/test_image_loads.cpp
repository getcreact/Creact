#include "gif_fixtures.h"
#include "memory_host.h"

#include "layout/image_loads.h"
#include "layout/image_measure.h"
#include "layout/layout.h"
#include "render/generated_images.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        std::string gif(uint16_t w, uint16_t h) {
            const std::vector<GifColor> palette{{255, 0, 0}, {0, 255, 0}};
            const GifFrameSpec frame{0, 0, w, h, std::vector<uint8_t>(size_t(w) * h, 0)};

            return buildGif(w, h, palette, {frame});
        }

        class CountingAssets final : public creact::IAssetSource {
        public:
            explicit CountingAssets(std::map<std::string, std::string> files) : files_(std::move(files)) {}

            bool read(const std::string &relPath, std::vector<uint8_t> &out) const override {
                ++reads;

                return files_.read(relPath, out);
            }

            bool exists(const std::string &relPath) const override { return files_.exists(relPath); }

            mutable int reads = 0;

        private:
            MemoryAssets files_;
        };

        struct Images {
            CountingAssets assets{{{"a.gif", gif(4, 2)}, {"b.gif", gif(6, 3)}}};
            creact::Layout layout;
            ImageLoads loads;
            std::vector<std::unique_ptr<PrimitiveNode>> nodes;

            PrimitiveNode &image(const std::string &asset) {
                auto node = std::make_unique<PrimitiveNode>();
                node->type = PrimitiveType::Image;
                node->handle = uint32_t(nodes.size() + 1);
                node->editMedia().imageAsset = asset;
                loads.track(node.get());
                nodes.push_back(std::move(node));

                return *nodes.back();
            }

            void frame() {
                loads.update(&assets, layout);
                loads.dispatch([](uint32_t, const std::string &) {});
            }
        };
    }

    TEST_CASE("image loads: one probe per asset while it has users, a new probe after its last user is gone") {
        Images f;
        PrimitiveNode &first = f.image("a.gif");
        PrimitiveNode &second = f.image("a.gif");
        f.frame();
        CHECK(f.assets.reads == 1);
        CHECK(first.media().image.width == doctest::Approx(4));
        CHECK(second.media().image.height == doctest::Approx(2));

        f.loads.forget(&first);
        PrimitiveNode &third = f.image("a.gif");
        f.frame();
        CHECK(f.assets.reads == 1);

        f.loads.forget(&third);
        second.editMedia().imageAsset = "b.gif";
        f.frame();
        CHECK(f.assets.reads == 2);
        CHECK(second.media().image.width == doctest::Approx(6));

        second.editMedia().imageAsset = "a.gif";
        f.frame();
        CHECK(f.assets.reads == 3);
        CHECK(second.media().image.width == doctest::Approx(4));
    }

    TEST_CASE("image loads: forgetting images out of order keeps the rest tracked and their sources shared") {
        Images f;
        PrimitiveNode &first = f.image("a.gif");
        PrimitiveNode &second = f.image("b.gif");
        PrimitiveNode &third = f.image("a.gif");
        f.frame();
        REQUIRE(f.assets.reads == 2);

        f.loads.forget(&first);
        f.loads.forget(&first);
        CHECK(f.loads.trackedCount() == 2);

        third.editMedia().imageAsset = "b.gif";
        f.frame();
        CHECK(f.assets.reads == 2);
        CHECK(third.media().image.width == doctest::Approx(6));

        f.loads.forget(&second);
        f.loads.forget(&third);
        CHECK(f.loads.trackedCount() == 0);

        f.image("b.gif");
        f.frame();
        CHECK(f.assets.reads == 3);
    }

    TEST_CASE("image loads: only image nodes are tracked, and forgetting anything else leaves the images alone") {
        Images f;
        PrimitiveNode &image = f.image("a.gif");
        PrimitiveNode box;
        box.handle = 1;
        f.loads.track(&box);
        f.loads.track(nullptr);
        CHECK(f.loads.trackedCount() == 1);

        f.loads.update(&f.assets, f.layout);
        f.loads.forget(&box);
        f.loads.forget(nullptr);
        CHECK(f.loads.trackedCount() == 1);
        CHECK(f.loads.hasPending());

        f.loads.forget(&image);
        CHECK(f.loads.trackedCount() == 0);
    }

    TEST_CASE("image loads: reload of all assets probes every image again, without new events") {
        Images f;
        f.image("a.gif");
        f.image("b.gif");
        f.frame();
        CHECK(f.assets.reads == 2);

        f.frame();
        CHECK(f.assets.reads == 2);

        f.loads.reload("");
        f.loads.update(&f.assets, f.layout);
        CHECK(f.assets.reads == 4);
        CHECK_FALSE(f.loads.hasPending());
    }

    TEST_CASE("image loads: a generated image is probed on every source change and never cached") {
        const std::string name = creact::newGeneratedImageName("test");
        creact::publishGeneratedImage(name, 4, 2, std::vector<uint32_t>(8, 0));

        Images f;
        f.image(name);
        PrimitiveNode &node = f.image(name);
        f.frame();
        CHECK(node.media().image.width == doctest::Approx(4));

        creact::publishGeneratedImage(name, 8, 4, std::vector<uint32_t>(32, 0));
        node.editMedia().imageAsset = "a.gif";
        f.frame();
        node.editMedia().imageAsset = name;
        f.frame();
        CHECK(node.media().image.width == doctest::Approx(8));
        CHECK(node.media().image.height == doctest::Approx(4));

        creact::releaseGeneratedImage(name);
    }
}
