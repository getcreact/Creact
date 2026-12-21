#include <doctest/doctest.h>

#include "creact/texture_resolver.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

namespace creact::test {
    namespace {
        struct StubCounters {
            std::unordered_set<std::string> missing;
            int uploads = 0;
            int destroys = 0;
            std::vector<uintptr_t> destroyed;
            std::vector<uintptr_t> live;
            uintptr_t nextHandle = 0x1000;
        };

        class StubUploader final : public creact::TextureUploader {
        public:
            explicit StubUploader(StubCounters &counters) : c_(counters) {}

            uintptr_t upload(const std::string &asset) override {
                ++c_.uploads;
                if (c_.missing.count(asset)) return 0;

                const uintptr_t handle = c_.nextHandle++;
                c_.live.push_back(handle);

                return handle;
            }

            void destroy(uintptr_t handle) override {
                ++c_.destroys;
                c_.destroyed.push_back(handle);
                std::erase(c_.live, handle);
            }

        private:
            StubCounters &c_;
        };

        class StubResolver final : public StubCounters, public creact::TextureResolver {
        public:
            explicit StubResolver(bool cacheFailures = true)
                : creact::TextureResolver(std::make_unique<StubUploader>(*this), cacheFailures) {}
        };

        class CountingUploader final : public creact::TextureUploader {
        public:
            explicit CountingUploader(std::atomic<int> &uploads) : uploads_(uploads) {}

            uintptr_t upload(const std::string &) override {
                uploads_.fetch_add(1);
                std::this_thread::yield();

                return 0x2000;
            }

            void destroy(uintptr_t) override {}

        private:
            std::atomic<int> &uploads_;
        };

        struct CountingResolver {
            std::atomic<int> uploads{0};
            creact::TextureResolver resolver{std::make_unique<CountingUploader>(uploads)};

            uintptr_t resolve(const std::string &asset) { return resolver.resolve(asset); }

            std::size_t cachedCount() const { return resolver.cachedCount(); }
        };
    }

    TEST_CASE("texture resolver: an asset is decoded once and then served from the cache") {
        StubResolver r;

        const uintptr_t first = r.resolve("images/logo.png");
        CHECK(first != 0);
        CHECK(r.uploads == 1);

        CHECK(r.resolve("images/logo.png") == first);
        CHECK(r.resolve("images/logo.png") == first);
        CHECK(r.uploads == 1);
        CHECK(r.cachedCount() == 1);
    }

    TEST_CASE("texture resolver: distinct assets get distinct textures") {
        StubResolver r;

        const uintptr_t a = r.resolve("a.png");
        const uintptr_t b = r.resolve("b.png");
        CHECK(a != b);
        CHECK(r.uploads == 2);
        CHECK(r.cachedCount() == 2);
    }

    TEST_CASE("texture resolver: an empty asset path never reaches the uploader") {
        StubResolver r;

        CHECK(r.resolve("") == 0);
        CHECK(r.uploads == 0);
        CHECK(r.cachedCount() == 0);
    }

    TEST_CASE("texture resolver: a failed decode is cached, so a missing file is not re-read every frame") {
        StubResolver r;
        r.missing.insert("gone.png");

        CHECK(r.resolve("gone.png") == 0);
        CHECK(r.resolve("gone.png") == 0);
        CHECK(r.resolve("gone.png") == 0);

        CHECK(r.uploads == 1);
        CHECK(r.cachedCount() == 1);
        CHECK(r.cachesFailures());
    }

    TEST_CASE("texture resolver: without failure caching a missing file is retried on every ask") {
        StubResolver r(false);
        r.missing.insert("gone.png");

        CHECK(r.resolve("gone.png") == 0);
        CHECK(r.resolve("gone.png") == 0);

        CHECK(r.uploads == 2);
        CHECK(r.cachedCount() == 0);
        CHECK_FALSE(r.cachesFailures());
    }

    TEST_CASE("texture resolver: invalidate destroys the texture and forces a re-decode") {
        StubResolver r;

        const uintptr_t first = r.resolve("images/logo.png");
        r.invalidate("images/logo.png");

        CHECK(r.destroys == 1);
        CHECK(r.destroyed.at(0) == first);
        CHECK(r.cachedCount() == 0);

        const uintptr_t second = r.resolve("images/logo.png");
        CHECK(r.uploads == 2);
        CHECK(second != first);
    }

    TEST_CASE("texture resolver: invalidate lets a hot-reloaded asset recover from a cached failure") {
        StubResolver r;
        r.missing.insert("late.png");

        CHECK(r.resolve("late.png") == 0);
        CHECK(r.resolve("late.png") == 0);
        CHECK(r.uploads == 1);

        r.missing.erase("late.png");
        CHECK(r.resolve("late.png") == 0);
        CHECK(r.uploads == 1);

        r.invalidate("late.png");
        CHECK(r.destroys == 0);
        CHECK(r.resolve("late.png") != 0);
        CHECK(r.uploads == 2);
    }

    TEST_CASE("texture resolver: invalidating an unknown asset is a no-op") {
        StubResolver r;
        r.resolve("a.png");

        r.invalidate("never-seen.png");

        CHECK(r.destroys == 0);
        CHECK(r.cachedCount() == 1);
    }

    TEST_CASE("texture resolver: invalidateAll destroys every texture and empties the cache") {
        StubResolver r;
        r.resolve("a.png");
        r.resolve("b.png");
        r.missing.insert("c.png");
        r.resolve("c.png");
        CHECK(r.cachedCount() == 3);

        r.invalidateAll();

        CHECK(r.destroys == 2);
        CHECK(r.cachedCount() == 0);
        CHECK(r.live.empty());

        r.resolve("a.png");
        CHECK(r.uploads == 4);
    }

    TEST_CASE("texture resolver: forgetAll empties the cache without touching the dead handles") {
        StubResolver r;
        r.resolve("a.png");
        r.resolve("b.png");

        r.forgetAll();

        CHECK(r.destroys == 0);
        CHECK(r.cachedCount() == 0);
        CHECK(r.live.size() == 2);
    }

    TEST_CASE("texture resolver: the destructor releases everything still cached") {
        StubCounters counters;
        {
            creact::TextureResolver r(std::make_unique<StubUploader>(counters));
            r.resolve("a.png");
            r.resolve("b.png");
            r.resolve("c.png");
        }

        CHECK(counters.destroys == 3);
        CHECK(counters.live.empty());
    }

    TEST_CASE("texture resolver: concurrent asks for one asset upload it exactly once") {
        CountingResolver r;

        std::vector<std::thread> threads;
        std::vector<uintptr_t> results(8, 0);
        for (int i = 0; i < 8; ++i) {
            threads.emplace_back([&r, &results, i] {
                for (int n = 0; n < 64; ++n) results[size_t(i)] = r.resolve("shared.png");
            });
        }
        for (auto &t: threads) t.join();

        CHECK(r.uploads.load() == 1);
        CHECK(r.cachedCount() == 1);
        for (uintptr_t handle: results) CHECK(handle == 0x2000);
    }
}
