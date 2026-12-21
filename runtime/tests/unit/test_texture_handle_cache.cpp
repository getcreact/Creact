#include <doctest/doctest.h>

#include "render/backend/texture_handle_cache.h"

#include <string>

namespace creact::test {
    TEST_CASE("texture handle cache: a resolver that is not ready yet is asked again") {
        TextureHandleCache<int *> cache;
        int texture = 0;
        int asks = 0;
        auto resolver = [&](const std::string &) -> int * { return ++asks == 1 ? nullptr : &texture; };

        CHECK(cache.get("late.png", resolver) == nullptr);
        CHECK(cache.get("late.png", resolver) == &texture);
        CHECK(cache.get("late.png", resolver) == &texture);
        CHECK(asks == 2);
    }

    TEST_CASE("texture handle cache: a resolved asset is kept until it is forgotten or the cache is cleared") {
        TextureHandleCache<int> cache;
        int asks = 0;
        auto resolver = [&](const std::string &) { return ++asks; };

        CHECK(cache.get("a.png", resolver) == 1);
        CHECK(cache.get("a.png", resolver) == 1);
        cache.forget("a.png");
        CHECK(cache.get("a.png", resolver) == 2);
        cache.clear();
        CHECK(cache.get("a.png", resolver) == 3);
    }
}
