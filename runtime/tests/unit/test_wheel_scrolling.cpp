#include "router_harness.h"
#include "string_search.h"
#include "touch_page_fixture.h"

#include "input/router/scroll.h"
#include "layout/scroll_physics.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        creact_event wheelEvent(float x, float y, float dx, float dy, uint64_t atMs = 0, bool precise = false) {
            creact_event e{};
            e.type = CREACT_EVENT_SCROLL;
            e.data.scroll.x = x;
            e.data.scroll.y = y;
            e.data.scroll.delta_x = dx;
            e.data.scroll.delta_y = dy;
            e.data.scroll.precise = precise ? 1 : 0;
            if (atMs) e.timestamp_ns = kGestureStartNs + atMs * kNsPerMs;

            return e;
        }

        creact_event preciseWheel(float x, float y, float dy) {
            return wheelEvent(x, y, 0, dy, 0, true);
        }

        struct NestedScrollers {
            TouchPage p;
            PrimitiveNode *inner = nullptr;

            explicit NestedScrollers(const char *innerExtra = "") : p(CREACT_SCROLL_PROFILE_GTK) {
                std::string json =
                    R"({"position":"absolute","left":0,"top":0,"width":200,"height":50,"overflow":"scroll")";
                json += innerExtra;
                json += "}";
                inner = p.h.tree.add(p.content, json);
                p.h.tree.add(inner, R"({"position":"absolute","left":0,"top":0,"width":200,"height":120})");
                p.h.tree.settle();
            }
        };
    }

    TEST_CASE("wheel scrolling: a notch eases over a short animation on the default profile and jumps on GTK") {
        TouchPage p;
        CHECK(p.h.send(wheelEvent(50, 50, 0, -1)));
        CHECK(p.scroller->layout.scrollY == 0.0f);
        CHECK(scrollDestinationY(p.scroller) == doctest::Approx(100.0f));
        p.h.tree.layout.tickScrollMomentum(0.05f);
        const float early = p.scroller->layout.scrollY;
        CHECK(early > 30.0f);
        CHECK(early < 100.0f);
        p.h.tree.layout.tickScrollMomentum(0.11f);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(100.0f));
        CHECK(p.scroller->layout.scrollVelocity == 0.0f);

        TouchPage gtk(CREACT_SCROLL_PROFILE_GTK);
        gtk.h.send(wheelEvent(50, 50, 0, -1));
        CHECK(gtk.scroller->layout.scrollY == doctest::Approx(100.0f));
    }

    TEST_CASE("wheel scrolling: notches scroll lines times line height; one-screen settings scroll pages (deltaMode 2)") {
        TouchPage p(CREACT_SCROLL_PROFILE_GTK);
        p.conventions.wheelLinesPerNotch = 4.0f;
        p.conventions.wheelLinePx = 10.0f;
        p.h.send(wheelEvent(50, 50, 0, -1));
        CHECK(p.scroller->layout.scrollY == doctest::Approx(40.0f));
        CHECK(contains(p.h.lastJson(p.content->handle, "wheel"), "\"deltaY\":40.00"));

        TouchPage page(CREACT_SCROLL_PROFILE_GTK);
        page.conventions.wheelLinesPerNotch = -1.0f;
        page.h.send(wheelEvent(50, 50, 0, -1));
        CHECK(page.scroller->layout.scrollY == doctest::Approx(87.5f));
        const std::string json = page.h.lastJson(page.content->handle, "wheel");
        CHECK(contains(json, "\"deltaMode\":2"));
        CHECK(contains(json, "\"deltaY\":1.00"));
    }

    TEST_CASE("wheel scrolling: precise deltas scroll 1:1 in logical px with no momentum of creact's own") {
        TouchPage p;
        const creact_event e = wheelEvent(100, 100, 0, -30, 0, true);
        CHECK(p.h.router->handleEvent(e, 400, 300, 800, 600));
        CHECK(p.scroller->layout.scrollY == doctest::Approx(15.0f));
        CHECK(contains(p.h.lastJson(p.content->handle, "wheel"), "\"deltaY\":15.00"));

        for (int i = 0; i < 10; ++i) p.h.router->handleEvent(e, 400, 300, 800, 600);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(165.0f));
        p.settle(120);
        CHECK(p.scroller->layout.scrollY == doctest::Approx(165.0f));
        CHECK(p.scroller->layout.scrollVelocity == 0.0f);
    }

    TEST_CASE("wheel scrolling: precise deltas past the edge rubber-band on macOS and spring back once they stop") {
        TouchPage mac(CREACT_SCROLL_PROFILE_MACOS);
        mac.h.send(preciseWheel(50, 50, 20));
        const float pulled = mac.scroller->layout.scrollY;
        CHECK(pulled < 0.0f);
        CHECK(pulled > -20.0f);
        mac.settle(2);
        CHECK(mac.scroller->layout.scrollY == pulled);
        mac.settle();
        CHECK(mac.scroller->layout.scrollY == doctest::Approx(0.0f));

        TouchPage win(CREACT_SCROLL_PROFILE_WINDOWS);
        win.h.send(preciseWheel(50, 50, 20));
        CHECK(win.scroller->layout.scrollY == 0.0f);
    }

    TEST_CASE("wheel scrolling: a gesture latches onto its scroller; at its end it doesn't chain until the gesture "
          "pauses") {
        NestedScrollers n;
        n.p.h.send(wheelEvent(50, 20, 0, -1, 10));
        CHECK(n.inner->layout.scrollY == doctest::Approx(70.0f));

        n.p.h.send(wheelEvent(50, 20, 0, -1, 100));
        CHECK(n.p.scroller->layout.scrollY == 0.0f);

        n.p.h.send(wheelEvent(50, 20, 0, -1, 1000));
        CHECK(n.p.scroller->layout.scrollY == doctest::Approx(100.0f));
    }

    TEST_CASE("wheel scrolling: overscroll-behavior contain keeps a scroller at its end from chaining") {
        NestedScrollers n(R"(,"overscrollBehaviorY":"contain")");
        n.inner->layout.scrollY = 70.0f;
        CHECK_FALSE(n.p.h.send(wheelEvent(50, 20, 0, -1, 10)));
        CHECK(n.p.scroller->layout.scrollY == 0.0f);

        CHECK(routeWheel(n.inner, 0.0f, 10.0f).target == nullptr);
        n.p.h.tree.props(n.inner, R"({"overscrollBehaviorY":"auto"})");
        CHECK(routeWheel(n.inner, 0.0f, 10.0f).target == n.p.scroller);
    }
}
