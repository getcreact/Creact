#include "engine_test_support.h"

#include <doctest/doctest.h>

#include <chrono>
#include <limits>
#include <thread>

namespace creact::test {
    namespace {
        void sleepMs(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }

    TEST_CASE("js event loop: a timer with a missing or unusable delay fires on the next tick") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.fired = 0; const bump = () => { fired++; };"
                       "setTimeout(bump, undefined); setTimeout(bump, NaN); setTimeout(bump, -5);"
                       "setTimeout(bump, 'soon'); setTimeout(bump, Infinity); setTimeout(bump);"));
        f.rt.tick();
        CHECK(f.holds("fired === 6"));
        CHECK(f.rt.nextDeadlineSeconds() == std::numeric_limits<float>::infinity());
    }

    TEST_CASE("js event loop: an interval with a NaN period still repeats") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.ticks = 0; globalThis.id = setInterval(() => { ticks++; }, NaN);"));
        for (int i = 0; i < 2; ++i) {
            sleepMs(3);
            f.rt.tick();
        }
        CHECK(f.holds("ticks >= 2"));
        REQUIRE(f.eval("clearInterval(id);"));
        CHECK(f.rt.nextDeadlineSeconds() == std::numeric_limits<float>::infinity());
    }

    TEST_CASE("js event loop: a runaway setTimeout(0) chain logs the pass-limit warning once") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.spins = 0; (function spin() { spins++; setTimeout(spin, 0); })();"));
        f.rt.tick();
        CHECK_MESSAGE(log.count("pass limit") == 1, log.all());
        f.rt.tick();
        CHECK(log.count("pass limit") == 1);
        CHECK(f.holds("spins > 64"));
    }

    TEST_CASE("js event loop: a throwing timer callback is logged and the other timers still fire") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.second = false;"
                       "setTimeout(() => { throw new Error('first timer broke'); }, 0);"
                       "setTimeout(() => { second = true; }, 0);"));
        f.rt.tick();
        CHECK(log.contains("first timer broke"));
        CHECK(f.holds("second"));
    }

    TEST_CASE("js event loop: a throwing microtask does not hold back the rest of the queue") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.ran = false;"
                       "queueMicrotask(() => { throw new Error('microtask broke'); });"
                       "queueMicrotask(() => { ran = true; });"));
        f.rt.tick();
        CHECK(log.contains("microtask broke"));
        CHECK(f.holds("ran"));
    }

    TEST_CASE("js event loop: an unhandled promise rejection is logged, a handled one is not") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("Promise.reject(new Error('nobody listens'));"
                       "Promise.reject(new Error('caught later')).catch(() => {});"
                       "const late = Promise.reject(new Error('handled in a microtask'));"
                       "queueMicrotask(() => late.catch(() => {}));"));
        f.rt.tick();
        CHECK_MESSAGE(log.contains("nobody listens"), log.all());
        CHECK_FALSE(log.contains("caught later"));
        CHECK_FALSE(log.contains("handled in a microtask"));
        CHECK(f.eval("globalThis.still = 'alive';"));
    }

    TEST_CASE("js event loop: a throwing animation frame callback does not stop the others") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.painted = false;"
                       "requestAnimationFrame(() => { throw new Error('frame broke'); });"
                       "requestAnimationFrame(() => { painted = true; });"));
        f.rt.tick();
        CHECK(log.contains("frame broke"));
        CHECK(f.holds("painted"));
    }

    TEST_CASE("js event loop: a frame cancelled by an earlier callback in the same batch does not run") {
        EngineFixture f;
        REQUIRE(f.eval("globalThis.ran = false; let later = 0;"
                       "requestAnimationFrame(() => cancelAnimationFrame(later));"
                       "later = requestAnimationFrame(() => { ran = true; });"));
        f.rt.tick();
        CHECK(f.holds("!ran"));
    }
}
