#ifndef CREACT_TESTS_UNIT_IMAGE_LOADS_FIXTURE_H
#define CREACT_TESTS_UNIT_IMAGE_LOADS_FIXTURE_H

#include "image_builders.h"
#include "layout_fixture.h"
#include "memory_host.h"

#include "layout/image_loads.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    inline constexpr const char *kImageErrorEvent = R"({"type":"error"})";

    struct SentImageEvent {
        uint32_t handle;
        std::string json;
    };

    struct ImageLoadsFixture {
        MemoryAssets assets{{
            {"wide.bmp", bmp(200, 50)},
            {"square.bmp", bmp(30, 30)},
            {"photo.png", pngHeader(640, 480)},
            {"clip.gif", singleFrameGif(12, 8)},
            {"junk.png", "this is not an image"},
            {"broken.gif", "GIF89a"},
            {"icon.svg", "<svg xmlns='http://www.w3.org/2000/svg' width='10' height='10'/>"},
        }};
        LayoutTree tree{1};
        creact::ImageLoads loads;
        creact::PrimitiveNode *row = nullptr;

        ImageLoadsFixture() { row = tree.add(tree.root, R"({"flexDirection":"row","alignItems":"flex-start"})"); }

        creact::PrimitiveNode *image(const std::string &json) {
            creact::PrimitiveNode *n = tree.add(row, json, creact::PrimitiveType::Image);
            loads.track(n);

            return n;
        }

        void frame() { frame(assets); }

        void frame(const MemoryAssets &source) {
            loads.update(&source, tree.layout);
            tree.settle();
        }

        std::vector<SentImageEvent> drain() {
            std::vector<SentImageEvent> sent;
            loads.dispatch([&sent](uint32_t handle, const std::string &json) { sent.push_back({handle, json}); });

            return sent;
        }
    };
}

#endif
