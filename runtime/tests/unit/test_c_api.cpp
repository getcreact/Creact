#include <doctest/doctest.h>

#include "allocation_counter.h"
#include "memory_host.h"

#include "creact/creact.h"
#include "creact/creact.hpp"
#include "creact/version.h"
#include "render/backend/text/system_font_index.h"

#include <cstddef>
#include <cstring>
#include <string>
#include <utility>

namespace creact::test {
    TEST_CASE("c api: a C++ Host's raw() handle drives the C API and lands on that same host") {
        creact::Host host(brokenHostInfo());
        creact_host *handle = host.raw();
        REQUIRE(handle != nullptr);

        CHECK(creact_host_ok(handle) == host.ok());
        CHECK(std::string(creact_host_last_error(handle)) == std::string(host.lastError()));
        CHECK(creact_host_needs_redraw(handle) == host.needsRedraw());
        CHECK(creact_host_next_deadline(handle) == host.nextDeadlineSeconds());
        CHECK(creact_host_reload_count(handle) == host.reloadCount());

        REQUIRE(host.isOpen());
        creact_host_set_open(handle, false);
        CHECK_FALSE(host.isOpen());
        CHECK(creact_host_is_open(handle) == host.isOpen());

        host.setOpen(true);
        CHECK(creact_host_is_open(handle));

        creact_host_tick(handle, 1.0f / 60.0f);
        creact_host_resize(handle, 640, 480, 2.0f);
        const char *probe = "{\"kind\":\"probe\"}";
        creact_host_push_event(handle, probe, std::strlen(probe));
        creact_host_request_redraw(handle);
        CHECK(host.needsRedraw());
    }

    TEST_CASE("c api: moving a Host moves the handle and leaves an inert Host behind") {
        creact::Host first(brokenHostInfo());
        creact_host *handle = first.raw();
        REQUIRE(handle != nullptr);

        creact::Host second(std::move(first));
        CHECK(second.raw() == handle);
        CHECK(first.raw() == nullptr);
        CHECK_FALSE(first.ok());
        CHECK_FALSE(first.isOpen());
        first.tick(1.0f / 60.0f);
        first.pushEvent("{}");

        creact::Host third(brokenHostInfo());
        third = std::move(second);
        CHECK(third.raw() == handle);
        CHECK(second.raw() == nullptr);
    }

    TEST_CASE("c api: a Host move-assigned over another destroys the one it replaces") {
        creact::Host keep(brokenHostInfo());
        systemFontIndex().finishScan();
        const long long before = liveAllocations();
        {
            creact::Host replaced(brokenHostInfo());
            replaced = std::move(keep);
        }

        CHECK(liveAllocations() - before <= 0);
    }

    TEST_CASE("c api: creact_event has a fixed size and layout") {
        static_assert(sizeof(creact_event) == CREACT_EVENT_SIZE);
        static_assert(sizeof(creact_event) == 320);
        static_assert(offsetof(creact_event, data) == 16);
        static_assert(sizeof(creact_text_event::text) == CREACT_EVENT_TEXT_MAX);
        static_assert(CREACT_EVENT_TEXT_MAX == 256);

        CHECK(sizeof(creact_event) == 320);
    }

    TEST_CASE("c api: creact_version matches the headers") {
        CHECK(creact_version() == CREACT_VERSION);
        CHECK((creact_version() >> 22) == CREACT_VERSION_MAJOR);
        CHECK(((creact_version() >> 12) & 0x3FF) == CREACT_VERSION_MINOR);
        CHECK((creact_version() & 0xFFF) == CREACT_VERSION_PATCH);
    }

    TEST_CASE("c api: creact_report_timing accepts a null label and can be called repeatedly") {
        CHECK_NOTHROW(creact_report_timing(nullptr));
        CHECK_NOTHROW(creact_report_timing("interval"));
    }
}
