#include "memory_host.h"

#include "creact/creact.hpp"

#include <doctest/doctest.h>

#include <string>

namespace creact::test {
    TEST_CASE("host diagnostics: a host that failed to start says why instead of only logging it") {
        creact::Host host(brokenHostInfo());
        REQUIRE_FALSE(host.ok());

        const char *const error = host.lastError();
        REQUIRE(error != nullptr);
        CHECK(std::string(error).find("app.bundle.js") != std::string::npos);
    }

    TEST_CASE("host diagnostics: a host that failed to start never tells an idle loop to sleep forever") {
        creact::Host host(brokenHostInfo());
        REQUIRE_FALSE(host.ok());

        CHECK(host.nextDeadlineSeconds() == 0.0f);
    }

    TEST_CASE("host diagnostics: a frame that was never drawn stays owed") {
        creact::Host host(brokenHostInfo());
        REQUIRE(host.needsRedraw());

        host.renderFrame(320, 240);
        CHECK(host.needsRedraw());

        host.renderInto(nullptr, nullptr, 320, 240);
        CHECK(host.needsRedraw());

        host.tick(1.0f / 60.0f);
        host.renderFrame(320, 240);
        CHECK(host.needsRedraw());
    }
}
