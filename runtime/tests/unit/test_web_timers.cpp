#include <doctest/doctest.h>

#include "engine_test_support.h"

#include <chrono>
#include <limits>
#include <thread>

namespace creact::test {
    namespace {
        void sleepMs(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }

    TEST_CASE("web timers: setTimeout passes its extra arguments to the callback") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.got = null;"
                       "setTimeout(function (a, b, c) { got = [a, b, c, arguments.length]; }, 0, 1, 'two', {three: 3});"
                       "globalThis.none = -1; setTimeout(function () { none = arguments.length; }, 0);"));
        f.rt.tick();
        CHECK(f.holds("got[0] === 1 && got[1] === 'two' && got[2].three === 3 && got[3] === 3"));
        CHECK(f.holds("none === 0"));
    }

    TEST_CASE("web timers: due timers fire in due order, not in the order they were set") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.order = '';"
                       "setTimeout(() => { order += 'a'; }, 10);"
                       "setTimeout(() => { order += 'b'; }, 5);"
                       "setTimeout(() => { order += 'c'; }, 5);"));
        sleepMs(20);
        f.rt.tick();
        CHECK(f.holds("order === 'bca'"));
    }

    TEST_CASE("web timers: a due timer cleared by an earlier callback in the same sweep does not run") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.ran = '';"
                       "setTimeout(() => { ran += 'a'; clearTimeout(cleared); }, 1);"
                       "globalThis.cleared = setTimeout(() => { ran += 'b'; }, 2);"
                       "setTimeout(() => { ran += 'c'; }, 3);"));
        sleepMs(20);
        f.rt.tick();
        CHECK(f.holds("ran === 'ac'"));
    }

    TEST_CASE("web timers: promise reactions from one timer run before the next timer") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.order = '';"
                       "setTimeout(() => { order += 'a'; Promise.resolve().then(() => { order += 'p'; }); }, 0);"
                       "setTimeout(() => { order += 'b'; }, 0);"));
        sleepMs(5);
        f.rt.tick();
        CHECK(f.holds("order === 'apb'"));
    }

    TEST_CASE("web timers: setInterval passes the same extra arguments on every run") {
        EngineFixture f;
        REQUIRE(f.eval(
            "globalThis.seen = [];"
            "const shared = {n: 0};"
            "globalThis.id = setInterval((obj, tag) => { obj.n++; seen.push(tag + obj.n); }, 1, shared, 'run');"));
        for (int i = 0; i < 3; ++i) {
            sleepMs(3);
            f.rt.tick();
        }
        CHECK(f.holds("seen.length >= 2 && seen[0] === 'run1' && seen[1] === 'run2'"));
        REQUIRE(f.eval("clearInterval(id);"));
        CHECK(f.rt.nextDeadlineSeconds() == std::numeric_limits<float>::infinity());
    }

    TEST_CASE("web timers: clearing a timer with arguments releases them") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.ran = false;"
                       "const id = setTimeout(() => { ran = true; }, 0, {big: new Array(1000).fill(1)}, 'x');"
                       "clearTimeout(id);"
                       "globalThis.pending = setTimeout(() => {}, 100000, {kept: true});"));
        f.rt.tick();
        CHECK(f.holds("ran === false"));
        f.rt.shutdown();
    }

    TEST_CASE("web timers: a string handler is ignored with a single warning") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.idA = setTimeout('globalThis.evaluated = true', 0);"
                       "globalThis.idB = setInterval('globalThis.evaluated = true', 0);"));
        f.rt.tick();
        CHECK(f.holds("globalThis.evaluated === undefined"));
        CHECK(f.holds("idA === 0 && idB === 0"));
        CHECK_MESSAGE(log.count("non-function handler") == 1, log.all());
    }

    TEST_CASE("native console: prints an Error with its name, message and stack") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("(function thrower() { console.error(new TypeError('bad thing')); })();"));
        CHECK_MESSAGE(log.contains("TypeError: bad thing"), log.all());
        CHECK_MESSAGE(log.contains("thrower"), log.all());
    }
}
