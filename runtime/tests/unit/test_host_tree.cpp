#include <doctest/doctest.h>

#include "module_fixture.h"

#include "host/host_tree.h"

namespace creact::test {
    TEST_CASE("host tree: destroying everything also frees nodes that were never attached to the root") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t attached = tree.createPrimitive("image", "", 0);
        const uint32_t detached = tree.createPrimitive("box", "", 0);
        const uint32_t detachedImage = tree.createPrimitive("image", "", 0);
        tree.setRoot(attached);
        tree.appendChild(detached, detachedImage);
        REQUIRE(tree.trackers().gifs().trackedCount() == 2);

        tree.destroyAll();

        CHECK(tree.root() == nullptr);
        CHECK(tree.nodeForHandle(attached) == nullptr);
        CHECK(tree.nodeForHandle(detached) == nullptr);
        CHECK(tree.nodeForHandle(detachedImage) == nullptr);
        CHECK(tree.trackers().gifs().trackedCount() == 0);
    }

    TEST_CASE("host tree: a recreated root starts without the nodes of the previous tree") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const uint32_t detached = tree.createPrimitive("image", "", 0);
        tree.destroyAll();
        tree.createRoot();

        CHECK(tree.nodeForHandle(detached) == nullptr);
        CHECK(tree.trackers().gifs().trackedCount() == 0);
    }
}
