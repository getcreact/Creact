#include "render/backend/layer_pool.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

namespace creact::test {
    namespace {
        struct TargetLog {
            int next = 1;
            std::vector<int> destroyed;

            int create() { return next++; }
        };
    }

    TEST_CASE("layer pool: a released target of the same size is reused, a busy one is not") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };

        const int a = pool.acquire(128, 64, create);
        const int b = pool.acquire(128, 64, create);
        CHECK(a != b);
        CHECK(pool.size() == 2);
        CHECK(pool.busy() == 2);

        pool.release(a);
        CHECK(pool.acquire(128, 64, create) == a);
        CHECK(pool.acquire(64, 64, create) == 3);
        CHECK(pool.size() == 3);
        CHECK(pool.pixels() == 128 * 64 * 2 + 64 * 64);
    }

    TEST_CASE("layer pool: a frame end frees every lease, idle targets are destroyed after the idle frame limit") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };
        const auto destroy = [&](int target, int, int) { targets.destroyed.push_back(target); };

        const int kept = pool.acquire(64, 64, create);
        const int idle = pool.acquire(128, 128, create);
        pool.endFrame(destroy);
        CHECK(pool.busy() == 0);
        for (uint32_t i = 0; i < LayerPool<int>::kIdleFrames; ++i) {
            CHECK(pool.acquire(64, 64, create) == kept);
            pool.endFrame(destroy);
        }

        CHECK(targets.destroyed == std::vector<int>{idle});
        CHECK(pool.size() == 1);
    }

    TEST_CASE("layer pool: a failed or empty create returns nothing and clear destroys busy and free targets") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };
        const auto destroy = [&](int target, int, int) { targets.destroyed.push_back(target); };

        const int busy = pool.acquire(64, 64, create);
        const int released = pool.acquire(64, 64, create);
        pool.release(released);
        CHECK(pool.acquire(32, 32, [](int, int) { return 0; }) == 0);
        CHECK(pool.acquire(0, 32, create) == 0);
        pool.clear(destroy);
        CHECK(targets.destroyed == std::vector<int>{busy, released});
        CHECK(pool.size() == 0);
    }

    TEST_CASE("layer pool: dropping free targets destroys only the ones not in use") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };
        const auto destroy = [&](int target, int, int) { targets.destroyed.push_back(target); };

        const int released = pool.acquire(64, 64, create);
        const int busy = pool.acquire(128, 128, create);
        pool.release(released);

        CHECK(pool.dropFree(destroy) == 1);
        CHECK(targets.destroyed == std::vector<int>{released});
        CHECK(pool.size() == 1);
        CHECK(pool.busy() == 1);
        CHECK(pool.dropFree(destroy) == 0);

        pool.release(busy);
        CHECK(pool.acquire(128, 128, create) == busy);
    }

    TEST_CASE("layer pool: free targets can be dropped while a new one is created") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };
        const auto destroy = [&](int target, int, int) { targets.destroyed.push_back(target); };

        const int released = pool.acquire(64, 64, create);
        pool.release(released);
        const int replacement = pool.acquire(128, 128, [&](int, int) {
            CHECK(pool.dropFree(destroy) == 1);

            return targets.create();
        });

        CHECK(replacement != 0);
        CHECK(targets.destroyed == std::vector<int>{released});
        CHECK(pool.size() == 1);
        CHECK(pool.busy() == 1);
    }

    TEST_CASE("layer pool: after a failed create it stops creating but still hands out free targets") {
        LayerPool<int> pool;
        TargetLog targets;
        const auto create = [&](int, int) { return targets.create(); };
        const auto destroy = [&](int target, int, int) { targets.destroyed.push_back(target); };

        const int first = pool.acquire(64, 64, create);
        pool.release(first);
        CHECK(pool.acquire(128, 128, [](int, int) { return 0; }) == 0);
        CHECK(pool.acquire(32, 32, create) == 0);
        CHECK(pool.acquire(64, 64, create) == first);

        pool.clear(destroy);
        CHECK(pool.acquire(32, 32, create) != 0);
    }
}
