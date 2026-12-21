#include "memory_host.h"
#include "router_harness.h"

#include "assets/asset_names.h"

#include <string>

namespace creact::test {
    namespace {
        constexpr const char *kLayoutCountingBundle =
            "var root = __cr_engine.createPrimitive('box', '{\"width\":320,\"height\":240}');"
            "__cr_engine.setRoot(root);"
            "globalThis.layouts = 0;"
            "__cr_native.setLayoutListener(function () { layouts++; });"
            "__cr_native.subscribe(function () { __cr_native.dispatch(String(layouts)); });";

        int hostLayoutCount(creact::Host &host, RecordingRouter &router) {
            host.pushEvent("report");
            settle(host);

            return std::stoi(router.last());
        }

        creact_event wheelDown(float x, float y) {
            creact_event wheel{};
            wheel.type = CREACT_EVENT_SCROLL;
            wheel.data.scroll.x = x;
            wheel.data.scroll.y = y;
            wheel.data.scroll.delta_y = -1.0f;

            return wheel;
        }

        void tickFrame(InputRouter &router) {
            router.tick(1.0f / 60.0f, 400.0f, 300.0f);
        }

        void startQuiet(InputRouter &router, PrimitiveNode *root) {
            router.setTreeRoot(root);
            tickFrame(router);
            router.takeVisualDirty();
        }

        void deliver(InputRouter &router, const creact_event &ev, int physicalW = 400, int physicalH = 300) {
            router.handleEvent(ev, 400, 300, physicalW, physicalH);
        }
    }

    TEST_CASE("router visual dirty: wheel scrolling a scroller raises the flag at once") {
        LayoutTree f;
        PrimitiveNode *scroller = f.add(f.root, R"({"width":200,"height":100,"overflow":"scroll"})");
        f.add(scroller, R"({"width":200,"height":1000})");
        f.settle(400.0f, 300.0f);
        scroller->layout.contentH = 1000.0f;

        InputRouter router(nullptr);
        startQuiet(router, f.root);

        CHECK(router.handleEvent(wheelDown(50.0f, 50.0f), 400, 300, 400, 300));
        CHECK(router.takeVisualDirty());
    }

    TEST_CASE("router visual dirty: pointer coordinates map from physical pixels onto the logical stage") {
        LayoutTree f;
        f.add(f.root, R"({"width":200,"height":150,"backgroundColor":"#ff0000"})");
        f.settle(400.0f, 300.0f);

        InputRouter router(nullptr);
        startQuiet(router, f.root);

        const creact_event outside = pointerMove(300.0f, 200.0f);
        deliver(router, outside);
        tickFrame(router);
        router.takeVisualDirty();

        deliver(router, outside, 800, 600);
        tickFrame(router);
        CHECK(router.takeVisualDirty());

        deliver(router, outside);
        tickFrame(router);
        CHECK(router.takeVisualDirty());
    }

    TEST_CASE("router visual dirty: a stationary gamepad cursor stops re-dispatching pointer moves") {
        RouterHarness h;
        h.tree.add(h.tree.root, R"({"width":400,"height":300,"backgroundColor":"#ff0000"})");
        h.tree.settle(400.0f, 300.0f);
        h.tick();
        h.router->takeVisualDirty();

        h.send(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 32767));
        h.clear();
        for (int i = 0; i < 4; ++i) h.tick();
        CHECK(h.router->cursorVisible());
        CHECK(h.countAll("pointerMove") > 0);

        h.send(gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 0));
        h.tick();
        h.router->takeVisualDirty();
        h.clear();

        for (int i = 0; i < 120; ++i) {
            h.tick();
            REQUIRE_FALSE(h.router->takeVisualDirty());
        }
        CHECK(h.countAll("pointerMove") == 0);
        CHECK(h.router->cursorVisible());
    }

    TEST_CASE("router visual dirty: a relayout still re-resolves hover under a stationary gamepad cursor") {
        LayoutTree f;
        PrimitiveNode *box = f.add(f.root, R"({"width":400,"height":300,"backgroundColor":"#ff0000"})");
        f.settle(400.0f, 300.0f);

        InputRouter router(nullptr);
        startQuiet(router, f.root);

        deliver(router, gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 32767));
        for (int i = 0; i < 4; ++i) tickFrame(router);
        CHECK(router.cursorHovered());

        deliver(router, gamepadAxis(CREACT_GAMEPAD_AXIS_LEFTX, 0));
        tickFrame(router);
        router.takeVisualDirty();
        tickFrame(router);
        REQUIRE_FALSE(router.takeVisualDirty());

        f.props(box, R"({"width":2,"height":2,"backgroundColor":"#ff0000"})");
        f.settle(400.0f, 300.0f);
        router.invalidateGeometry();
        tickFrame(router);
        CHECK(router.takeVisualDirty());
    }

    TEST_CASE("router visual dirty: a wheel event does not make the host lay out again") {
        MemoryAssets assets({{creact::asset_names::kBundle, kLayoutCountingBundle}});
        RecordingRouter bridge;
        creact::Host host(hostInfo(&assets, &bridge));
        REQUIRE(host.ok());
        host.setOpen(true);
        settle(host);
        settle(host);
        const int settled = hostLayoutCount(host, bridge);

        host.handleEvent(wheelDown(100.0f, 100.0f));
        settle(host);
        settle(host);

        CHECK(hostLayoutCount(host, bridge) == settled);
    }
}
