#include "engine/bindings/os_random.h"

#include <doctest/doctest.h>

#include <array>
#include <cstdint>

namespace creact::test {
    TEST_CASE("os random: answers with different bytes each call") {
        std::array<uint8_t, 32> first{};
        std::array<uint8_t, 32> second{};
        REQUIRE(creact::fillFromOsRandom(first));
        REQUIRE(creact::fillFromOsRandom(second));
        CHECK(first != second);
    }
}
