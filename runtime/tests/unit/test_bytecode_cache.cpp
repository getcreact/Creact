#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "file_fixtures.h"

#include <filesystem>
#include <string>

namespace creact::test {
    namespace {
        constexpr const char *kBundle = "globalThis.__probe = 41 + 1;";

        JSRuntime::BundleLoadPath runOnce(const std::string &cache, const char *source) {
            EngineFixture fx;
            JSRuntime::BundleLoadPath took = JSRuntime::BundleLoadPath::Source;
            std::string err;
            REQUIRE_MESSAGE(fx.rt.evalBundleCached(source, "<test-bundle>", cache, &err, &took), err);

            return took;
        }

        JSRuntime::BundleLoadPath runWithCacheBytes(const std::string &cache, const std::string &bytes) {
            writeFile(cache, bytes);

            return runOnce(cache, kBundle);
        }

        std::string withTailFlipped(std::string bytes) {
            for (size_t i = bytes.size() - 16; i < bytes.size(); ++i) bytes[i] ^= 0xFF;

            return bytes;
        }
    }

    TEST_CASE("bytecode cache: a cold run compiles from source and writes the cache") {
        TempDir dir("cold");
        const std::string cache = dir.file("app.bundle.qbc");
        REQUIRE_FALSE(std::filesystem::exists(cache));

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
        CHECK(std::filesystem::exists(cache));
        CHECK(std::filesystem::file_size(cache) > 0);
        CHECK_FALSE(std::filesystem::exists(cache + ".tmp"));
    }

    TEST_CASE("bytecode cache: a warm run restores the image instead of recompiling") {
        TempDir dir("warm");
        const std::string cache = dir.file("app.bundle.qbc");

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
        const std::string firstBytes = readFile(cache);

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Cache);
        CHECK(readFile(cache) == firstBytes);
    }

    TEST_CASE("bytecode cache: the restored image runs the bundle") {
        TempDir dir("exec");
        const std::string cache = dir.file("app.bundle.qbc");
        runOnce(cache, kBundle);

        EngineFixture fx;
        JSRuntime::BundleLoadPath took = JSRuntime::BundleLoadPath::Source;
        std::string err;
        REQUIRE(fx.rt.evalBundleCached(kBundle, "<test-bundle>", cache, &err, &took));
        REQUIRE(took == JSRuntime::BundleLoadPath::Cache);
        CHECK(fx.holds("globalThis.__probe === 42"));
    }

    TEST_CASE("bytecode cache: changing the bundle invalidates the cache") {
        TempDir dir("stale");
        const std::string cache = dir.file("app.bundle.qbc");
        constexpr const char *changed = "globalThis.__probe = 40 + 3;";
        REQUIRE(std::string(changed).size() == std::string(kBundle).size());

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Cache);
        CHECK(runOnce(cache, changed) == JSRuntime::BundleLoadPath::Source);
        CHECK(runOnce(cache, changed) == JSRuntime::BundleLoadPath::Cache);
        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
    }

    TEST_CASE("bytecode cache: a damaged cache falls back to source and is rewritten") {
        TempDir dir("corrupt");
        const std::string cache = dir.file("app.bundle.qbc");
        runOnce(cache, kBundle);
        const std::string good = readFile(cache);
        REQUIRE(good.size() > 64);

        SUBCASE("payload bytes flipped") {
            CHECK(runWithCacheBytes(cache, withTailFlipped(good)) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("header magic clobbered") {
            CHECK(runWithCacheBytes(cache, "XXXX" + good.substr(4)) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("format version bumped") {
            std::string bad = good;
            bad[4] = char(0x7F);
            CHECK(runWithCacheBytes(cache, bad) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("truncated mid-payload") {
            CHECK(runWithCacheBytes(cache, good.substr(0, good.size() / 2)) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("truncated mid-header") {
            CHECK(runWithCacheBytes(cache, good.substr(0, 12)) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("empty file") {
            CHECK(runWithCacheBytes(cache, std::string()) == JSRuntime::BundleLoadPath::Source);
        }

        SUBCASE("garbage of plausible length") {
            CHECK(runWithCacheBytes(cache, std::string(good.size(), '\x5A')) == JSRuntime::BundleLoadPath::Source);
        }

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Cache);
    }

    TEST_CASE("bytecode cache: a cache path that cannot be written is logged and still runs the bundle") {
        TempDir dir("unwritable");
        const std::string cache = dir.file("missing/app.bundle.qbc");
        LogCapture log;

        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
        CHECK(log.contains("bytecode cache not written"));
        CHECK_FALSE(std::filesystem::exists(cache));
        CHECK(runOnce(cache, kBundle) == JSRuntime::BundleLoadPath::Source);
    }

    TEST_CASE("bytecode cache: an empty cache path turns caching off") {
        EngineFixture fx;
        JSRuntime::BundleLoadPath took = JSRuntime::BundleLoadPath::Cache;
        std::string err;
        CHECK(fx.rt.evalBundleCached(kBundle, "<test-bundle>", std::string(), &err, &took));
        CHECK(took == JSRuntime::BundleLoadPath::Source);
        CHECK(fx.holds("globalThis.__probe === 42"));
    }

    TEST_CASE("bytecode cache: a compile error is reported and not cached") {
        TempDir dir("syntax");
        const std::string cache = dir.file("app.bundle.qbc");

        EngineFixture fx;
        std::string err;
        CHECK_FALSE(fx.rt.evalBundleCached("function ( { syntax error", "<bad>", cache, &err));
        CHECK_FALSE(err.empty());
        CHECK_FALSE(std::filesystem::exists(cache));
    }
}
