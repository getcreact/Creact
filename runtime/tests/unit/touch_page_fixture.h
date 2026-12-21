#ifndef CREACT_TESTS_UNIT_TOUCH_PAGE_FIXTURE_H
#define CREACT_TESTS_UNIT_TOUCH_PAGE_FIXTURE_H

#include "router_harness.h"

#include <cstdint>
#include <string>

namespace creact::test {
    inline constexpr uint64_t kNsPerMs = 1000000ull;
    inline constexpr uint64_t kGestureStartNs = 5000ull * kNsPerMs;

    struct TouchPage {
        double clockMs = 0.0;
        RouterHarness h{[this] { return clockMs; }};
        creact::PrimitiveNode *scroller = nullptr;
        creact::PrimitiveNode *content = nullptr;
        creact::PlatformConventions conventions;

        explicit TouchPage(creact_scroll_profile profile = CREACT_SCROLL_PROFILE_DEFAULT,
                           const char *scrollerExtra = "") {
            conventions.scrollProfile = profile;
            h.router->setConventions(&conventions);
            h.tree.layout.setConventions(&conventions);
            std::string json =
                R"({"position":"absolute","left":0,"top":0,"width":200,"height":100,"overflow":"scroll")";
            json += scrollerExtra;
            json += "}";
            scroller = h.tree.add(h.tree.root, json);
            content = h.tree.add(scroller, R"({"position":"absolute","left":0,"top":0,"width":200,"height":1000})");
            h.tree.settle();
        }

        bool touch(creact_event_type type, float x, float y, uint64_t atMs) {
            creact_event e = touchAt(type, x, y, 7);
            e.timestamp_ns = kGestureStartNs + atMs * kNsPerMs;

            return h.send(e);
        }

        void settle(int frames = 600) {
            for (int i = 0; i < frames; ++i) h.tree.layout.tickScrollMomentum(1.0f / 60.0f);
        }
    };
}

#endif
