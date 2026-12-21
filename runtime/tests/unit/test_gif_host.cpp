#include "gif_builders.h"
#include "memory_host.h"
#include "module_fixture.h"

#include "assets/asset_names.h"
#include "host/host_tree.h"
#include "render/backend/draw/draw_list.h"
#include "render/gif/gif_animations.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("gif host: an animated image draws its current frame texture instead of its source") {
        PrimitiveNode node;
        node.type = PrimitiveType::Image;
        node.editMedia().imageAsset = "a.gif";
        node.layout.w = 16.0f;
        node.layout.h = 16.0f;
        std::vector<std::string> asked;
        const DrawList::TextureResolver resolver = [&](std::string_view asset) -> void * {
            asked.emplace_back(asset);

            return reinterpret_cast<void *>(uintptr_t(0x10));
        };

        DrawList list;
        list.build(&node, resolver, nullptr, 1.0f);
        node.editMedia().gif.asset = "creact:gif/test";
        list.build(&node, resolver, nullptr, 1.0f);
        REQUIRE(asked.size() == 2);
        CHECK(asked[0] == "a.gif");
        CHECK(asked[1] == "creact:gif/test");
    }

    TEST_CASE("gif host: image primitives are tracked from create to destroy") {
        HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t box = tree.createPrimitive("box", "", 0);
        const uint32_t image = tree.createPrimitive("image", "", 0);
        const uint32_t sprite = tree.createPrimitive("sprite", "", 0);
        tree.setRoot(box);
        tree.appendChild(box, image);
        tree.appendChild(box, sprite);
        CHECK(tree.trackers().gifs().trackedCount() == 2);

        tree.destroyPrimitive(box);
        CHECK(tree.trackers().gifs().trackedCount() == 0);
        tree.destroyAll();
    }

    TEST_CASE("gif host: the next deadline is the next frame boundary, not an immediate redraw") {
        const char *bundle = "var h = __cr_engine.createPrimitive('image', "
                             "'{\"width\":20,\"height\":20,\"src\":\"spin.gif\"}');"
                             "__cr_engine.setRoot(h);";
        MemoryAssets assets({{asset_names::kBundle, bundle}, {"spin.gif", countingGif({30, 30})}});
        RecordingRouter router;
        Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        settle(host);
        const float deadline = host.nextDeadlineSeconds();
        CHECK(deadline > 0.0f);
        CHECK(deadline <= 0.3f);
    }
}
