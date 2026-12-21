#include <doctest/doctest.h>

#include "core/ascii.h"

#include <ostream>
#include <string_view>

namespace creact::test {
    TEST_CASE("ascii trim: empty and all-whitespace input give an empty view") {
        CHECK(trimAscii("").empty());
        CHECK(trimAscii(" \t\r\n ").empty());
    }

    TEST_CASE("ascii trim: strips spaces, tabs and newlines at both ends, keeps inner whitespace") {
        CHECK(trimAscii("  a b  ") == "a b");
        CHECK(trimAscii("\t\na\tb\r\n") == "a\tb");
        CHECK(trimAscii("ab") == "ab");
    }

    TEST_CASE("ascii trim: works on a view that is not null-terminated") {
        const std::string_view text = " ab  cd";
        const std::string_view head = text.substr(0, 4);
        CHECK(trimAscii(head) == "ab");
        CHECK(trimAscii(head).data() == text.data() + 1);
    }
}
