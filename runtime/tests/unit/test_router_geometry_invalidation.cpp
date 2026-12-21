#include "host/host_tree.h"
#include "module_fixture.h"
#include "router_harness.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

namespace creact::test {
    TEST_CASE("router geometry invalidation: hover finds a node that moved under a resting pointer") {
        RouterHarness h;
        PrimitiveNode *under = h.tree.add(h.tree.root,
                                          R"({"position":"absolute","left":0,"top":0,"width":100,"height":100})");
        PrimitiveNode *mover = h.tree.add(h.tree.root,
                                          R"({"position":"absolute","left":250,"top":150,"width":60,"height":60})");
        h.tree.settle();
        h.send(pointerMove(30.0f, 30.0f));
        h.tick();
        REQUIRE(h.saw(under->handle, "pointerEnter"));

        h.tree.props(mover, R"({"left":10,"top":10})");
        h.tree.settle();
        h.clear();
        h.router->invalidateGeometry();
        h.tick();

        CHECK(h.saw(mover->handle, "pointerEnter"));
    }

    TEST_CASE("router geometry invalidation: host tree changes invalidate the router's cached bounds") {
        HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const std::string fixedBox = R"({"position":"absolute","left":0,"top":0,"width":100,"height":100})";
        const std::string farBox = R"({"position":"absolute","left":250,"top":150,"width":60,"height":60})";
        const uint32_t under = tree.createPrimitive("box", fixedBox.c_str(), fixedBox.size());
        const uint32_t mover = tree.createPrimitive("box", farBox.c_str(), farBox.size());
        tree.appendChild(tree.root()->handle, under);
        tree.appendChild(tree.root()->handle, mover);
        tree.layout().calculate(tree.root(), 400.0f, 300.0f);

        RouterHarness h;
        h.router->setTreeRoot(tree.root());
        tree.setInput(h.router.get());
        h.send(pointerMove(30.0f, 30.0f));
        h.tick();
        REQUIRE(h.saw(under, "pointerEnter"));

        const std::string moved = R"({"left":10,"top":10})";
        tree.setProps(mover, moved.c_str(), moved.size());
        tree.layout().calculate(tree.root(), 400.0f, 300.0f);
        h.send(pointerMove(31.0f, 31.0f));
        h.tick();

        CHECK(h.saw(mover, "pointerEnter"));
        tree.setInput(nullptr);
        tree.destroyAll();
    }

    TEST_CASE("router geometry invalidation: a scroller added after the last scan is watched for scroll events") {
        RouterHarness h;
        h.tick();
        PrimitiveNode *scroller = h.tree.add(h.tree.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        h.tree.add(scroller, R"({"height":400,"flexShrink":0})");
        h.tree.settle();
        h.router->invalidateGeometry();
        h.tick();

        scroller->layout.scrollY = 50.0f;
        h.tick();

        CHECK(h.count(scroller->handle, "scroll") == 1);
    }
}
