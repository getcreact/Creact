#include <doctest/doctest.h>

#include "c_host_fixture.h"
#include "event_builders.h"

#include "creact/creact.h"

#include <cstdint>

namespace creact::test {
    namespace {
        struct ButtonProbe {
            void *user = nullptr;
            int confirmCalls = 0;
            int cancelCalls = 0;
            int actionCalls = 0;
        };

        int32_t onButton(void *user, int32_t role) {
            auto *p = static_cast<ButtonProbe *>(user);
            p->user = user;
            if (role == CREACT_BUTTON_ROLE_CONFIRM) ++p->confirmCalls;

            if (role == CREACT_BUTTON_ROLE_CANCEL) ++p->cancelCalls;

            if (role == CREACT_BUTTON_ROLE_ACTION) ++p->actionCalls;

            return 900 + role;
        }

        void pressNorth(creact_host *host) {
            settle(host);
            const creact_event press = gamepadButton(CREACT_EVENT_GAMEPAD_BUTTON_DOWN, CREACT_GAMEPAD_BUTTON_NORTH);
            creact_host_handle_event(host, &press);
        }
    }

    TEST_CASE("c api buttons: create info resolves the gamepad buttons through the embedder") {
        ButtonProbe probe;
        creact_host_create_info ci = brokenCHostInfo();
        ci.resolve_button = &onButton;
        ci.resolve_button_user = &probe;

        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);
        pressNorth(guard.host);

        CHECK(probe.confirmCalls >= 1);
        CHECK(probe.cancelCalls >= 1);
        CHECK(probe.actionCalls >= 1);
        CHECK(probe.user == &probe);
    }

    TEST_CASE("c api buttons: the resolvers stay unbound when create info leaves them null") {
        ButtonProbe probe;
        creact_host_create_info ci = brokenCHostInfo();
        ci.resolve_button_user = &probe;

        HostGuard guard(ci);
        REQUIRE(guard.host != nullptr);
        pressNorth(guard.host);

        CHECK(probe.confirmCalls == 0);
        CHECK(probe.cancelCalls == 0);
        CHECK(probe.actionCalls == 0);
    }
}
