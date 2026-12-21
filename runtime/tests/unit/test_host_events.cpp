#include "bundle_host_fixture.h"
#include "creact/creact.h"
#include "creact/creact.hpp"
#include "memory_host.h"

#include <doctest/doctest.h>

#include <atomic>
#include <string>
#include <thread>

namespace creact::test {
    TEST_CASE("host events: every event pushed from another thread during hot reloads reaches JS") {
        BundleHost h(kEchoBundle);
        constexpr int kEvents = 2000;
        std::atomic<bool> done{false};
        std::thread pusher([&] {
            for (int i = 0; i < kEvents; ++i) h.host.pushEvent("{\"n\":" + std::to_string(i) + "}");
            done = true;
        });

        for (int frame = 0; !done || frame % 3 != 0; ++frame) {
            if (frame % 3 == 0) h.host.reload();

            settle(h.host);
        }
        pusher.join();
        settle(h.host);

        CHECK(h.router.count() == kEvents);
        CHECK(h.host.reloadCount() > 0);
    }

    TEST_CASE("host events: an event pushed before a reload is delivered to the remounted bundle") {
        BundleHost h(kEchoBundle);

        h.host.pushEvent("{\"kept\":true}");
        h.host.reload();
        settle(h.host);

        CHECK(h.router.last() == "{\"kept\":true}");
    }

    TEST_CASE("host events: pushed events wait while the host is closed") {
        BundleHost h(kEchoBundle);

        h.host.setOpen(false);
        h.host.pushEvent("{}");
        settle(h.host);
        CHECK(h.router.count() == 0);

        h.host.setOpen(true);
        CHECK(h.host.nextDeadlineSeconds() == 0.0f);
        settle(h.host);
        CHECK(h.router.count() == 1);
    }

    TEST_CASE("host events: pushing wakes the host loop once until the pushed events are delivered") {
        BundleHost h(kEchoBundle);
        std::atomic<int> wakes{0};
        h.host.setWake([&] { ++wakes; });

        h.host.pushEvent("{\"n\":1}");
        h.host.pushEvent("{\"n\":2}");
        CHECK(wakes == 1);

        settle(h.host);
        CHECK(h.router.count() == 2);

        h.host.pushEvent("{\"n\":3}");
        CHECK(wakes == 2);
    }

    TEST_CASE("host events: a wake callback that delivers and pushes again does not wake itself") {
        BundleHost h(kEchoBundle);
        int wakes = 0;
        h.host.setWake([&] {
            if (++wakes > 1) return;

            h.host.tick(0.0f);
            h.host.pushEvent("{\"from\":\"wake\"}");
        });

        h.host.pushEvent("{}");
        settle(h.host);

        CHECK(wakes == 1);
        CHECK(h.router.count() == 2);
        CHECK(h.router.last() == "{\"from\":\"wake\"}");
    }

    TEST_CASE("host events: pushing through the C API calls the wake set through the C API") {
        BundleHost h(kEchoBundle);
        int wakes = 0;
        creact_host_set_wake(h.host.raw(), [](void *user) { ++*static_cast<int *>(user); }, &wakes);

        creact_host_push_event(h.host.raw(), "{}", 2);

        CHECK(wakes == 1);
    }
}
