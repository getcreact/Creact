#include "host/handle_table.h"
#include "render/node_handle.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace creact::test {
    TEST_CASE("handle table: the null handle never resolves") {
        const HandleTable table;
        CHECK(table.lookup(HandleTable::kNull) == nullptr);
    }

    TEST_CASE("handle table: allocated handles are distinct, non-null and resolve to their pointer") {
        HandleTable table;
        int a = 1;
        int b = 2;
        int c = 3;

        const uint32_t ha = table.allocate(&a);
        const uint32_t hb = table.allocate(&b);
        const uint32_t hc = table.allocate(&c);

        CHECK(ha != HandleTable::kNull);
        CHECK(hb != HandleTable::kNull);
        CHECK(hc != HandleTable::kNull);
        CHECK(ha != hb);
        CHECK(hb != hc);
        CHECK(table.lookupAs<int>(ha) == &a);
        CHECK(table.lookupAs<int>(hb) == &b);
        CHECK(table.lookupAs<int>(hc) == &c);
        CHECK(table.liveCount() == 3);
    }

    TEST_CASE("handle table: a released handle no longer resolves") {
        HandleTable table;
        int x = 42;
        const uint32_t handle = table.allocate(&x);
        REQUIRE(table.lookup(handle) == &x);

        table.release(handle);
        CHECK(table.lookup(handle) == nullptr);
        CHECK(table.liveCount() == 0);
    }

    TEST_CASE("handle table: a reused slot gets a new generation, so the old handle stays dead") {
        HandleTable table;
        int a = 1;
        int b = 2;

        const uint32_t ha = table.allocate(&a);
        table.release(ha);
        const uint32_t hb = table.allocate(&b);

        CHECK(ha != hb);
        CHECK(table.lookup(hb) == &b);
        CHECK(table.lookup(ha) == nullptr);
    }

    TEST_CASE("handle table: releasing the null handle changes nothing") {
        HandleTable table;
        int x = 5;
        const uint32_t handle = table.allocate(&x);

        table.release(HandleTable::kNull);
        CHECK(table.liveCount() == 1);
        CHECK(table.lookup(handle) == &x);
    }

    TEST_CASE("handle table: releasing a stale handle leaves the slot's new owner alone") {
        HandleTable table;
        int a = 1;
        int b = 2;
        int c = 3;
        const uint32_t stale = table.allocate(&a);
        table.release(stale);
        table.release(stale);

        const uint32_t first = table.allocate(&b);
        const uint32_t second = table.allocate(&c);
        CHECK(nodeHandleIndex(first) != nodeHandleIndex(second));

        table.release(stale);
        CHECK(table.liveCount() == 2);
        CHECK(table.lookup(first) == &b);
        CHECK(table.lookup(second) == &c);
    }

    TEST_CASE("handle table: the live count follows many allocations and releases") {
        constexpr size_t kCount = 1000;
        HandleTable table;
        std::array<int, kCount> values{};
        std::array<uint32_t, kCount> handles{};
        for (size_t i = 0; i < kCount; ++i) handles[i] = table.allocate(&values[i]);
        CHECK(table.liveCount() == kCount);

        for (size_t i = 0; i < kCount; i += 2) table.release(handles[i]);
        CHECK(table.liveCount() == kCount / 2);

        for (size_t i = 1; i < kCount; i += 2) CHECK(table.lookupAs<int>(handles[i]) == &values[i]);
        for (size_t i = 0; i < kCount; i += 2) CHECK(table.lookup(handles[i]) == nullptr);
    }

    TEST_CASE("handle table: a node handle's index is its slot, shared by a reused handle") {
        HandleTable table;
        int a = 1;
        int b = 2;
        int c = 3;
        const uint32_t ha = table.allocate(&a);
        const uint32_t hb = table.allocate(&b);
        CHECK(nodeHandleIndex(ha) == 1);
        CHECK(nodeHandleIndex(hb) == 2);

        table.release(ha);
        const uint32_t hc = table.allocate(&c);
        CHECK(hc != ha);
        CHECK(nodeHandleIndex(hc) == nodeHandleIndex(ha));
    }
}
