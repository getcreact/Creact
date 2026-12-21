#include "engine_test_support.h"

#include "engine/js_runtime.h"

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <thread>

namespace creact::test {
    namespace {
        void sleepMs(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }

    TEST_CASE("js errors: console formats symbols and unprintable values without leaking an exception") {
        LogCapture log;
        EngineFixture f;
        CHECK(f.eval("console.log('sym', Symbol('tag'));"));
        CHECK_MESSAGE(log.contains("sym Symbol(tag)"), log.all());
        CHECK(f.eval("console.log('json', { toJSON() { throw new Error('no json'); } });"));
        CHECK(log.contains("json [unstringifiable]"));
    }

    TEST_CASE("js errors: an exception whose message cannot be printed is still reported") {
        EngineFixture f;
        std::string err;
        CHECK_FALSE(f.eval("throw Symbol('odd');", &err));
        CHECK_MESSAGE(err.find("Symbol(odd)") != std::string::npos, err);
        CHECK_FALSE(f.eval("throw { toString() { throw new Error('nope'); } };", &err));
        CHECK_FALSE(err.empty());
        CHECK(f.eval("globalThis.fine = true;"));
    }

    TEST_CASE("js errors: an exhausted JS heap is reported once, with its usage, until calls succeed again") {
        LogCapture log;
        RecordingDriver driver;
        JSRuntime::Options opts = EngineFixture::options(&driver);
        opts.memoryLimit = 8 * 1024 * 1024;
        JSRuntime rt(opts);
        std::string err;
        REQUIRE_MESSAGE(rt.init(&err), err);
        REQUIRE_MESSAGE(rt.evalBundle("globalThis.hog = []; let ticks = 0;"
                                      "setInterval(() => { if (hog) for (;;) hog.push({ a: 1, b: 2 }); }, 0);"
                                      "setInterval(() => { if (++ticks === 12) hog = null; }, 0);",
                                      "<t>", &err),
                        err);

        for (int i = 0; i < 16; ++i) {
            sleepMs(2);
            rt.tick();
        }

        CHECK_MESSAGE(log.count("no exception value (null)") == 1, log.all());
        CHECK_MESSAGE(log.contains("the heap limit is exhausted"), log.all());
        CHECK_MESSAGE(log.contains("of a 8388608-byte limit"), log.all());
        CHECK_FALSE(log.contains("succeed again"));

        sleepMs(600);
        rt.tick();
        CHECK_MESSAGE(log.count("succeed again") == 1, log.all());
        CHECK_FALSE(log.contains("; 0 later exceptions"));
        CHECK_MESSAGE(rt.evalBundle("globalThis.fine = [1, 2, 3].map((x) => ({ x }));", "<t>", &err), err);
    }

    TEST_CASE("js errors: a script that throws null or undefined is reported as having no exception value") {
        EngineFixture f;
        std::string err;
        CHECK_FALSE(f.eval("throw null;", &err));
        CHECK_MESSAGE(err.find("no exception value (null)") != std::string::npos, err);
        CHECK_FALSE(f.eval("throw undefined;", &err));
        CHECK_MESSAGE(err.find("no exception value (undefined)") != std::string::npos, err);
        CHECK(err.find("heap limit is exhausted") == std::string::npos);
    }
}
