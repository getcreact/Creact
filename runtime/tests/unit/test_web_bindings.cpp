#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "web_platform_fixture.h"

#include <filesystem>

namespace creact::test {
    TEST_CASE("web crypto: getRandomValues fills the view in place and differs between calls") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        CHECK(f.holds("typeof __cr_platform.getRandomValues === 'function'"));
        CHECK(f.eval("var a = new Uint8Array(64), b = new Uint8Array(64);"
                     "__cr_platform.getRandomValues(a); __cr_platform.getRandomValues(b);"));
        CHECK(f.holds("a.some(function (x) { return x !== 0; })"));
        CHECK(f.holds("a.join() !== b.join()"));
        CHECK(platform.randomCalls == 2);

        CHECK(f.eval("var big = new Uint8Array(32); __cr_platform.getRandomValues(big.subarray(8, 24));"));
        CHECK(f.holds("big.slice(0, 8).every(function (x) { return x === 0; })"));
        CHECK(f.holds("big.slice(24).every(function (x) { return x === 0; })"));
        CHECK(f.holds("big.slice(8, 24).some(function (x) { return x !== 0; })"));

        CHECK(f.holds("(function () { try { __cr_platform.getRandomValues(new Uint8Array(65537)); return false; }"
                      " catch (e) { return e instanceof RangeError; } })()"));
        CHECK(f.holds("(function () { try { __cr_platform.getRandomValues([1, 2]); return false; }"
                      " catch (e) { return e instanceof TypeError; } })()"));
        CHECK(f.eval("__cr_platform.getRandomValues(new Uint8Array(0));"));
    }

    TEST_CASE("web crypto: the platform's CSPRNG wins, and no platform still works") {
        FakeWebPlatform platform;
        platform.provideRandom = true;
        WebFixture f(&platform);
        CHECK(f.eval("var c = new Uint8Array(70000).subarray(0, 65536); __cr_platform.getRandomValues(c);"));
        CHECK(f.holds("c.every(function (x) { return x === 0x5A; })"));

        WebFixture bare(nullptr);
        CHECK(bare.eval("var d = new Uint8Array(16); __cr_platform.getRandomValues(d);"));
        CHECK(bare.holds("d.some(function (x) { return x !== 0; })"));
        CHECK(bare.holds("__cr_platform.storagePersistent() === false"));
        CHECK(bare.holds("__cr_platform.httpAvailable() === false && __cr_platform.webSocketAvailable() === false"));
        CHECK(bare.holds("__cr_platform.openUrl('https://example.com') === false"));
        CHECK(bare.holds("__cr_platform.clipboardWriteText('x') === false"));
        CHECK(bare.holds("__cr_platform.clipboardReadText(function () {}) === false"));
        CHECK(bare.holds("__cr_platform.webSocketConnect('wss://a.test', [], function () {}) === 0"));
    }

    TEST_CASE("web platform: version reads major.minor.patch and hardwareConcurrency is at least 1") {
        WebFixture f(nullptr);
        CHECK(f.holds("/^\\d+\\.\\d+\\.\\d+$/.test(__cr_platform.version)"));
        CHECK(f.holds("__cr_platform.hardwareConcurrency() >= 1"));
    }

    TEST_CASE("web storage: the snapshot round-trips across two runtimes, in a directory created on demand") {
        TempDir temp("web_storage");
        FakeWebPlatform platform;
        platform.dir = (temp.path() / "nested" / "store").string();
        const std::filesystem::path file = temp.path() / "nested" / "store" / "localStorage.json";
        {
            WebFixture f(&platform);
            CHECK(f.holds("__cr_platform.storagePersistent() === true"));
            CHECK(f.holds("__cr_platform.storageLoad() === null"));
            CHECK(f.eval("__cr_platform.storageSave('{\"a\":\"1\"}');"));
            CHECK_FALSE(std::filesystem::exists(file));
            f.rt.tick();
            CHECK(readOnceWritten(file, "{\"a\":\"1\"}") == "{\"a\":\"1\"}");
            CHECK_FALSE(std::filesystem::exists(temp.path() / "nested" / "store" / "localStorage.json.tmp"));

            CHECK(f.eval("__cr_platform.storageSave('{\"a\":\"2\"}');"));
            CHECK(f.holds("__cr_platform.storageLoad() === '{\"a\":\"2\"}'"));
        }
        CHECK(readFile(file.string()) == "{\"a\":\"2\"}");

        WebFixture second(&platform);
        CHECK(second.holds("__cr_platform.storageLoad() === '{\"a\":\"2\"}'"));
    }

    TEST_CASE("web storage: a corrupted or non-object file loads as null") {
        TempDir temp("web_storage_bad");
        FakeWebPlatform platform;
        platform.dir = temp.path().string();

        writeFile(temp / "localStorage.json", "{not json");
        {
            WebFixture f(&platform);
            CHECK(f.holds("__cr_platform.storageLoad() === null"));
            CHECK(f.holds("__cr_platform.storageLoad() === null"));
        }

        writeFile(temp / "localStorage.json", "[1, 2]");
        WebFixture f(&platform);
        CHECK(f.holds("__cr_platform.storageLoad() === null"));
        CHECK(f.eval("__cr_platform.storageSave('{}');"));
        f.rt.tick();
        f.rt.shutdown();
        CHECK(readFile((temp / "localStorage.json").string()) == "{}");
    }

    TEST_CASE("web storage: without a directory it lives in memory") {
        FakeWebPlatform platform;
        WebFixture f(&platform);
        CHECK(f.holds("__cr_platform.storagePersistent() === false"));
        CHECK(f.holds("__cr_platform.storageLoad() === null"));
        CHECK(f.eval("__cr_platform.storageSave('{\"k\":\"v\"}');"));
        f.rt.tick();
        CHECK(f.holds("__cr_platform.storageLoad() === '{\"k\":\"v\"}'"));
    }
}
