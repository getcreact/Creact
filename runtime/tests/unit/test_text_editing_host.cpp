#include <doctest/doctest.h>

#include "c_host_fixture.h"
#include "event_builders.h"
#include "memory_host.h"

#include "assets/asset_names.h"
#include "creact/creact.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace creact::test {
    TEST_CASE("text editing host: Host::setClipboard carries copy and paste for a focused field") {
        const char *bundle = "var h = __cr_engine.createPrimitive('textinput', "
                             "'{\"width\":100,\"height\":20,\"value\":\"hello\"}');"
                             "__cr_engine.setRoot(h); __cr_native.setFocus(h);";
        MemoryAssets assets({{creact::asset_names::kBundle, bundle}});
        RecordingRouter router;
        creact::Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        std::vector<std::string> writes;
        std::string clipboard = " world";
        host.setClipboard(
            [&](std::string_view text) {
                writes.emplace_back(text);

                return true;
            },
            [&](creact::Host::ClipboardReadDone done) { done(clipboard); });
        settle(host);

        const auto press = [&](const char *key, uint16_t mods) {
            host.handleEvent(keyEvent(CREACT_EVENT_KEY_DOWN, key, mods));
        };

        press("End", CREACT_KMOD_NONE);
        press("V", CREACT_KMOD_CTRL);
        press("A", CREACT_KMOD_CTRL);
        press("C", CREACT_KMOD_CTRL);
        REQUIRE(writes.size() == 1);
        CHECK(writes[0] == "hello world");

        host.setClipboard({}, {});
        press("C", CREACT_KMOD_CTRL);
        CHECK(writes.size() == 1);
    }

    TEST_CASE("text editing host: Host::setPrimarySelection carries the selection out and a middle click paste in") {
        const char *bundle = "var h = __cr_engine.createPrimitive('textinput', "
                             "'{\"width\":100,\"height\":20,\"value\":\"hello\"}');"
                             "__cr_engine.setRoot(h); __cr_native.setFocus(h);";
        MemoryAssets assets({{creact::asset_names::kBundle, bundle}});
        RecordingRouter router;
        creact::Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());

        std::vector<std::string> writes;
        host.setPrimarySelection(
            [&](std::string_view text) {
                writes.emplace_back(text);

                return true;
            },
            [&](creact::Host::ClipboardReadDone done) { done(std::string("!")); });
        settle(host);

        host.handleEvent(keyEvent(CREACT_EVENT_KEY_DOWN, "A", CREACT_KMOD_CTRL));
        REQUIRE_FALSE(writes.empty());
        CHECK(writes.back() == "hello");

        host.handleEvent(pointerAt(CREACT_EVENT_POINTER_DOWN, 99.0f, 10.0f, CREACT_POINTER_BUTTON_MIDDLE));
        host.handleEvent(pointerAt(CREACT_EVENT_POINTER_UP, 99.0f, 10.0f, CREACT_POINTER_BUTTON_MIDDLE));
        host.handleEvent(keyEvent(CREACT_EVENT_KEY_DOWN, "A", CREACT_KMOD_CTRL));
        CHECK(writes.back() == "hello!");
    }

    TEST_CASE("text editing host: the C primary selection setter accepts null hosts and null halves without crashing") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        creact_host_set_primary_selection(nullptr, nullptr, nullptr, nullptr);
        creact_host_set_primary_selection(guard.host, nullptr, nullptr, nullptr);
        creact_host_set_primary_selection(
            guard.host, [](void *, const char *) { return true; },
            [](void *, creact_clipboard_done_fn done, void *request) { done(request, "x", true); }, nullptr);
        creact_host_set_primary_selection(guard.host, nullptr, nullptr, nullptr);
    }

    TEST_CASE("text editing host: the C clipboard setter accepts null hosts and null halves without crashing") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        creact_host_set_clipboard(nullptr, nullptr, nullptr, nullptr);
        creact_host_set_clipboard(guard.host, nullptr, nullptr, nullptr);
        creact_host_set_clipboard(
            guard.host, [](void *, const char *) { return true; },
            [](void *, creact_clipboard_done_fn done, void *request) { done(request, "x", true); }, nullptr);
        creact_host_set_clipboard(guard.host, nullptr, nullptr, nullptr);
    }
}
