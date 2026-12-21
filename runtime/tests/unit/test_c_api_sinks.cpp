#include <doctest/doctest.h>

#include "allocation_counter.h"
#include "c_host_fixture.h"
#include "event_builders.h"

#include "creact/creact.h"
#include "render/backend/text/system_font_index.h"

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        struct Probe {
            void *cursorUser = nullptr;
            int32_t lastCursor = CREACT_CURSOR_DEFAULT;
            int cursorCalls = 0;

            void *textUser = nullptr;
            bool lastActive = true;
            int textCalls = 0;
        };

        void onCursor(void *user, int32_t shape) {
            auto *p = static_cast<Probe *>(user);
            p->cursorUser = user;
            p->lastCursor = shape;
            ++p->cursorCalls;
        }

        void onTextInput(void *user, bool active, float, float, float, float, float) {
            auto *p = static_cast<Probe *>(user);
            p->textUser = user;
            p->lastActive = active;
            ++p->textCalls;
        }

        int32_t buttonAsItself(void *, int32_t role) {
            return role;
        }

        void installSinks(creact_host *host, Probe &probe) {
            creact_host_set_cursor_sink(host, &onCursor, &probe);
            creact_host_set_text_input_sink(host, &onTextInput, &probe);
        }

        void clearSinks(creact_host *host) {
            creact_host_set_cursor_sink(host, nullptr, nullptr);
            creact_host_set_text_input_sink(host, nullptr, nullptr);
        }

        void movePointer(creact_host *host, float x, float y) {
            const creact_event move = pointerMove(x, y);
            creact_host_handle_event(host, &move);
            settle(host);
        }

        long long churnHosts(int iterations, bool withSinks) {
            const long long before = liveAllocations();
            for (int i = 0; i < iterations; ++i) {
                Probe probe;
                creact_host_create_info ci = brokenCHostInfo();
                if (withSinks) ci.resolve_button = &buttonAsItself;

                creact_host *host = creact_host_create(&ci);
                if (withSinks) installSinks(host, probe);

                creact_host_destroy(host);
            }

            return liveAllocations() - before;
        }
    }

    TEST_CASE("c api sinks: an installed cursor sink fires") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        settle(guard.host);

        Probe probe;
        creact_host_set_cursor_sink(guard.host, &onCursor, &probe);
        CHECK(probe.cursorCalls == 0);

        movePointer(guard.host, 12.0f, 34.0f);

        CHECK(probe.cursorCalls == 1);
        CHECK(probe.cursorUser == &probe);
        CHECK(probe.lastCursor == CREACT_CURSOR_DEFAULT);
    }

    TEST_CASE("c api sinks: a null cursor sink stops the callbacks") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        settle(guard.host);

        Probe probe;
        creact_host_set_cursor_sink(guard.host, &onCursor, &probe);
        movePointer(guard.host, 12.0f, 34.0f);
        REQUIRE(probe.cursorCalls == 1);

        creact_host_set_cursor_sink(guard.host, nullptr, nullptr);
        movePointer(guard.host, 56.0f, 78.0f);

        CHECK(probe.cursorCalls == 1);

        creact_host_set_cursor_sink(guard.host, &onCursor, &probe);
        movePointer(guard.host, 90.0f, 12.0f);
        CHECK(probe.cursorCalls == 2);
    }

    TEST_CASE("c api sinks: an installed text input sink fires") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        Probe probe;
        creact_host_set_text_input_sink(guard.host, &onTextInput, &probe);

        CHECK(probe.textCalls == 1);
        CHECK(probe.textUser == &probe);
        CHECK(probe.lastActive == false);
    }

    TEST_CASE("c api sinks: a null text input sink stops the callbacks") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        Probe first;
        creact_host_set_text_input_sink(guard.host, &onTextInput, &first);
        REQUIRE(first.textCalls == 1);

        creact_host_set_text_input_sink(guard.host, nullptr, nullptr);
        const int quiesced = first.textCalls;

        Probe second;
        creact_host_set_text_input_sink(guard.host, &onTextInput, &second);

        CHECK(first.textCalls == quiesced);
        CHECK(second.textCalls == 1);
        CHECK(second.textUser == &second);
    }

    TEST_CASE("c api sinks: texture invalidation takes a name, empty, null, or a null host") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);
        const std::string before = creact_host_last_error(guard.host);

        creact_host_invalidate_texture(guard.host, "images/logo.png");
        creact_host_invalidate_texture(guard.host, "");
        creact_host_invalidate_texture(guard.host, nullptr);
        creact_host_invalidate_texture(nullptr, "images/logo.png");

        CHECK(std::string(creact_host_last_error(guard.host)) == before);
    }

    TEST_CASE("c api sinks: reinstalling a sink allocates nothing") {
        creact_host_create_info ci = brokenCHostInfo();
        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);

        Probe probe;
        installSinks(guard.host, probe);
        systemFontIndex().finishScan();

        const long long before = liveAllocations();
        for (int i = 0; i < 10000; ++i) {
            installSinks(guard.host, probe);
            clearSinks(guard.host);
        }
        const long long leaked = liveAllocations() - before;

        INFO("net allocations across 10000 install/clear rounds: " << leaked);
        CHECK(leaked == 0);
    }

    TEST_CASE("c api sinks: a thousand hosts with sinks leak no more than a thousand without") {
        churnHosts(4, true);
        churnHosts(4, false);
        systemFontIndex().finishScan();

        const long long withoutSinks = churnHosts(1000, false);
        const long long withSinks = churnHosts(1000, true);

        INFO("net allocations without sinks: " << withoutSinks << ", with sinks: " << withSinks);
        CHECK(withSinks == withoutSinks);
    }
}
