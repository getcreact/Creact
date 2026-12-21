#include "engine/native_stack.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("native stack: a thread whose stack bounds are unknown still gets a bounded JS stack") {
        CHECK(maxJsStackSize(StackBounds{}, 0x7FFF0000u) == kUnknownStackBudgetBytes);
    }

    TEST_CASE("native stack: known bounds leave a native reserve below the JS stack") {
        const StackBounds bounds{0x100000u, 0x200000u};

        CHECK(maxJsStackSize(bounds, 0x1F0000u) == 0x1F0000u - (0x100000u + 0x40000u));
        CHECK(maxJsStackSize(bounds, 0x120000u) == 1);
    }

    TEST_CASE("native stack: a small stack keeps a quarter of its size as the native reserve") {
        const StackBounds bounds{0x100000u, 0x140000u};

        CHECK(maxJsStackSize(bounds, 0x130000u) == 0x130000u - (0x100000u + 0x10000u));
    }
}
