#include "engine_test_support.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("command ring bindings: the ring buffer cannot be transferred out from under the engine" * doctest::skip(!CREACT_ENABLE_COMMAND_RING)) {
        EngineFixture f;
        CHECK(f.holds("(function () { try { __cr_engine.ring.transfer(1); return false; }"
                      " catch (e) { return e instanceof TypeError; } })()"));
        CHECK(f.holds("(function () { try { ArrayBuffer.prototype.transfer.call(__cr_engine.ring, 8); return false; }"
                      " catch (e) { return e instanceof TypeError; } })()"));
        CHECK(f.holds("__cr_engine.ring instanceof SharedArrayBuffer"));
        CHECK(f.holds("__cr_engine.ring.byteLength === __cr_engine.ringDataBase + __cr_engine.ringCapacity"));
        CHECK(f.holds("(function () {"
                      "  const u32 = new Uint32Array(__cr_engine.ring);"
                      "  const at = __cr_engine.ringDataBase >> 2;"
                      "  u32[at] = 6; u32[at + 1] = 7;"
                      "  return __cr_engine.flush(8) === 1;"
                      "})()"));
        REQUIRE_FALSE(f.driver.calls.empty());
        CHECK(f.driver.calls.back() == "setRoot 7");
    }

    TEST_CASE("command ring bindings: a C++ exception from the driver surfaces as a JS error, or as a failed ring flush" * doctest::skip(!CREACT_ENABLE_COMMAND_RING)) {
        EngineFixture f;
        f.driver.throwOnAppend = true;
        bool ok = false;
        CHECK_NOTHROW(ok = f.eval("try { __cr_engine.appendChild(1, 2); globalThis.err = 'none'; }"
                                  "catch (e) { globalThis.err = String(e.message); }"));
        CHECK(ok);
        CHECK(f.holds("err.includes('driver refused appendChild')"));
        CHECK_NOTHROW(ok = f.eval("const u32 = new Uint32Array(__cr_engine.ring);"
                                  "const at = __cr_engine.ringDataBase >> 2;"
                                  "u32[at] = 3; u32[at + 1] = 1; u32[at + 2] = 2;"
                                  "globalThis.flushResult = __cr_engine.flush(12);"));
        CHECK(ok);
        CHECK(f.holds("flushResult === -1"));
        CHECK(f.eval("globalThis.alive = true;"));
    }

    TEST_CASE("command ring bindings: sending JSON props while the ring is installed is diagnosed once" * doctest::skip(!CREACT_ENABLE_COMMAND_RING)) {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("__cr_engine.createPrimitive('box', '{\"width\":1}');"
                       "__cr_engine.setProps(1, '{\"width\":2}');"));
        CHECK_MESSAGE(log.count("JSON path") == 1, log.all());
    }

    TEST_CASE("command ring bindings: the JSON path is not diagnosed when the bundle forces it or already flushed" * doctest::skip(!CREACT_ENABLE_COMMAND_RING)) {
        LogCapture log;
        EngineFixture forced;
        REQUIRE(forced.eval("globalThis.__cr_force_json = true;"
                            "__cr_engine.createPrimitive('box', '{\"width\":1}');"));
        EngineFixture flushed;
        REQUIRE(flushed.eval("const u32 = new Uint32Array(__cr_engine.ring);"
                             "u32[__cr_engine.ringDataBase >> 2] = 0;"
                             "__cr_engine.flush(4);"
                             "__cr_engine.setProps(1, '{\"width\":2}');"));
        EngineFixture ringOnly;
        REQUIRE(ringOnly.eval("__cr_engine.createPrimitive('box', '');"));
        CHECK_FALSE(log.contains("JSON path"));
    }

    TEST_CASE("command ring bindings: the build switch decides whether the ring is installed, and a build without it says so") {
        LogCapture log;
        EngineFixture f;
        if constexpr (CREACT_ENABLE_COMMAND_RING != 0) {
            CHECK(f.holds("__cr_engine.ring instanceof SharedArrayBuffer && typeof __cr_engine.flush === 'function'"));
            CHECK_FALSE_MESSAGE(log.contains("command ring: disabled at build time"), log.all());
        } else {
            CHECK(f.holds("typeof __cr_engine.ring === 'undefined' && typeof __cr_engine.flush === 'undefined'"));
            CHECK_MESSAGE(log.contains("command ring: disabled at build time"), log.all());
        }
    }
}
