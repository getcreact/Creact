#include "image_builders.h"
#include "memory_host.h"
#include "module_fixture.h"

#include "assets/asset_names.h"
#include "host/host_tree.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        std::string imageEventBundle(const std::string &src) {
            return "var root = __cr_engine.createPrimitive('box', '{\"alignItems\":\"flex-start\"}');"
                   "var img = __cr_engine.createPrimitive('image', '{\"src\":\"" +
                   src +
                   "\"}');"
                   "__cr_engine.appendChild(root, img);"
                   "__cr_engine.setRoot(root);"
                   "__cr_input.subscribe(function (h, e) {"
                   "  if (h !== img) return;"
                   "  var r = __cr_native.getNodeRect(img);"
                   "  __cr_native.dispatch(e + ' ' + r.w + 'x' + r.h);"
                   "});";
        }

        std::string imageEventSeenByJs(const std::string &src) {
            MemoryAssets assets({{creact::asset_names::kBundle, imageEventBundle(src)}, {"wide.bmp", bmp(200, 50)}});
            RecordingRouter router;
            creact::Host host(hostInfo(&assets, &router));
            REQUIRE(host.ok());

            settle(host);
            settle(host);
            REQUIRE(router.count() == 1);

            return router.last();
        }
    }

    TEST_CASE("image host: the host tree tracks only image primitives, until they are destroyed") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t box = tree.createPrimitive("box", "", 0);
        const uint32_t image = tree.createPrimitive("image", "", 0);
        const uint32_t sprite = tree.createPrimitive("sprite", "", 0);
        tree.setRoot(box);
        tree.appendChild(box, image);
        tree.appendChild(box, sprite);
        CHECK(tree.trackers().imageLoads().trackedCount() == 1);

        tree.destroyPrimitive(box);
        CHECK(tree.trackers().imageLoads().trackedCount() == 0);
        tree.destroyAll();
    }

    TEST_CASE("image host: onLoad reaches JS once, after layout knows the natural size") {
        CHECK(imageEventSeenByJs("wide.bmp") == R"({"type":"load","naturalWidth":200,"naturalHeight":50} 200x50)");
    }

    TEST_CASE("image host: onError reaches JS once for a missing file") {
        CHECK(imageEventSeenByJs("nope.png") == R"({"type":"error"} 0x0)");
    }
}
