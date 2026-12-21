#include "module_fixture.h"
#include "router_harness.h"
#include "string_search.h"

#include "host/host_tree.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct CapturePage {
            RouterHarness h;
            PrimitiveNode *target = nullptr;
            PrimitiveNode *other = nullptr;

            CapturePage() {
                target = h.tree.add(h.tree.root,
                                    R"({"position":"absolute","left":0,"top":0,"width":200,"height":100})");
                other = h.tree.add(h.tree.root, R"({"position":"absolute","left":300,"top":0,"width":80,"height":80})");
                h.tree.settle();
            }

            bool capture(bool on) { return h.router->setPointerCapture(target, 0, on); }
        };
    }

    TEST_CASE("pointer capture: moves, release and click retarget to the capturing node; got/lost fire in order") {
        CapturePage p;
        CHECK_FALSE(p.capture(true));

        p.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 50, 50));
        CHECK(p.capture(true));
        CHECK_FALSE(p.h.saw(p.target->handle, "gotPointerCapture"));

        p.h.clear();
        p.h.send(pointerMove(320, 20));
        p.h.tick();
        CHECK(p.h.count(p.target->handle, "gotPointerCapture") == 1);
        CHECK(p.h.saw(p.target->handle, "pointerMove"));
        CHECK_FALSE(p.h.saw(p.other->handle, "pointerMove"));

        p.h.clear();
        p.h.send(pointerAt(CREACT_EVENT_POINTER_UP, 320, 20));
        const std::vector<std::string> types = p.h.typesFor(p.target->handle);
        REQUIRE(types.size() >= 3);
        CHECK(types.front() == "pointerUp");
        CHECK(types.back() == "lostPointerCapture");
        CHECK(p.h.saw(p.target->handle, "click"));
        CHECK_FALSE(p.h.saw(p.other->handle, "pointerUp"));
        CHECK_FALSE(p.capture(false));
    }

    TEST_CASE("pointer capture: release sends lostPointerCapture; moves go to the hovered node, echoed to presser") {
        CapturePage p;
        p.h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 50, 50));
        REQUIRE(p.capture(true));
        CHECK(p.capture(false));
        p.h.clear();
        p.h.send(pointerMove(320, 20));
        p.h.tick();

        CHECK(p.h.saw(p.target->handle, "gotPointerCapture"));
        CHECK(p.h.saw(p.target->handle, "lostPointerCapture"));
        CHECK(p.h.saw(p.other->handle, "pointerMove"));
        CHECK(contains(p.h.lastJson(p.target->handle, "pointerMove"), "\"echo\":true"));
    }

    TEST_CASE("pointer capture: the host tree forwards setPointerCapture to the input router") {
        HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const std::string json = R"({"width":100,"height":100})";
        const uint32_t box = tree.createPrimitive("box", json.c_str(), json.size());
        tree.setRoot(box);
        tree.layout().calculate(tree.root(), 400.0f, 300.0f);
        CHECK_FALSE(tree.setPointerCapture(box, 0, true));

        RouterHarness h;
        h.router->setTreeRoot(tree.root());
        tree.setInput(h.router.get());
        h.send(pointerAt(CREACT_EVENT_POINTER_DOWN, 50, 50));
        CHECK_FALSE(tree.setPointerCapture(0xFFFFu, 0, true));
        CHECK(tree.setPointerCapture(box, 0, true));
        CHECK(tree.setPointerCapture(box, 0, false));
        CHECK_FALSE(tree.setPointerCapture(box, 0, false));

        tree.setInput(nullptr);
        tree.destroyAll();
    }
}
