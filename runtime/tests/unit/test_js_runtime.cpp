#include "engine_test_support.h"

#include "engine/js_runtime.h"

#include <doctest/doctest.h>

#include <limits>
#include <string>
#include <thread>

namespace creact::test {
    namespace {
        constexpr const char *kCatchesRangeError = "(function () {"
                                                   "  try { (function recurse() { recurse(); })(); return false; }"
                                                   "  catch (e) { return e instanceof RangeError; }"
                                                   "})()";
    }

    TEST_CASE("js runtime: runaway recursion throws a RangeError instead of overflowing the native stack") {
        EngineFixture f;
        std::string err;
        CHECK_FALSE(f.eval("function down() { return down() + 1; } down();", &err));
        CHECK(err.find("RangeError") != std::string::npos);
        CHECK(f.holds(kCatchesRangeError));
        CHECK(f.eval("globalThis.after = 1 + 1;"));
        CHECK(f.holds("after === 2"));
    }

    TEST_CASE("js runtime: a 1000-deep recursion fits the engine stack") {
        EngineFixture f;
        CHECK(f.holds("(function depth(n) { return n === 0 ? 0 : 1 + depth(n - 1); })(1000) === 1000"));
    }

    TEST_CASE("js runtime: the stack guard follows the thread that drives the engine") {
        EngineFixture f;
        bool ranNormalCode = false;
        bool caughtOverflow = false;
        std::thread worker([&] {
            ranNormalCode = f.holds("[1, 2, 3].map((x) => x * 2).join() === '2,4,6'");
            caughtOverflow = f.holds(kCatchesRangeError);
            f.rt.tick();
        });
        worker.join();
        CHECK(ranNormalCode);
        CHECK(caughtOverflow);
        CHECK(f.holds(kCatchesRangeError));
    }

    TEST_CASE("js runtime: shutdown before init leaves the runtime usable") {
        RecordingDriver driver;
        JSRuntime rt(EngineFixture::options(&driver));
        rt.shutdown();
        rt.tick();
        rt.pushEvent("{}");
        CHECK(rt.nextDeadlineSeconds() == std::numeric_limits<float>::infinity());

        std::string err;
        REQUIRE_MESSAGE(rt.init(&err), err);
        CHECK_MESSAGE(rt.evalBundle("globalThis.ok = true;", "<t>", &err), err);
        rt.shutdown();
        REQUIRE_MESSAGE(rt.init(&err), err);
        CHECK_MESSAGE(rt.evalBundle("globalThis.ok = true;", "<t>", &err), err);
    }
}
