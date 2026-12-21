#include <doctest/doctest.h>

#include "render/style/filter_chain.h"

namespace creact::test {
    TEST_CASE("filter chain: negative filter amounts are rejected") {
        FilterChain chain;
        CHECK_FALSE(parseFilterChain("grayscale(-1)", &chain));
        CHECK_FALSE(chain.filter.hasMatrix);
        CHECK_FALSE(parseFilterChain("brightness(-50%)", &chain));
        CHECK_FALSE(parseFilterChain("opacity(-0.5)", &chain));
    }

    TEST_CASE("filter chain: a negative hue rotation is a valid angle") {
        FilterChain chain;
        CHECK(parseFilterChain("hue-rotate(-90deg)", &chain));
        CHECK(chain.filter.hasMatrix);
    }

    TEST_CASE("filter chain: an invalid function still applies the valid ones") {
        FilterChain chain;
        CHECK_FALSE(parseFilterChain("blur(2px) grayscale(-1)", &chain));
        CHECK(chain.filter.blur == doctest::Approx(2.0f));
    }
}
