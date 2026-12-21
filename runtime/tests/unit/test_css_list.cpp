#include <doctest/doctest.h>

#include "render/style/animation/css_list.h"

#include <ostream>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("css list: function arguments stay together and blank text gives no items") {
        CHECK(splitCssList("a 1s cubic-bezier(0.1, 0.2, 0.3, 0.4), b 2s") ==
              std::vector<std::string>{"a 1s cubic-bezier(0.1, 0.2, 0.3, 0.4)", "b 2s"});
        CHECK(splitCssList("   ").empty());
    }

    TEST_CASE("css list: items are trimmed and empty items are kept") {
        CHECK(splitCssList(" a ,, b ") == std::vector<std::string>{"a", "", "b"});
    }
}
