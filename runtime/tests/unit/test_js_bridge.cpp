#include "engine_test_support.h"

#include "engine/js_runtime.h"

#include <doctest/doctest.h>

namespace creact::test {
    TEST_CASE("js bridge: a throwing native subscriber does not stop delivery or later ticks") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("globalThis.got = [];"
                       "__cr_native.subscribe(() => { throw new Error('subscriber broke'); });"
                       "__cr_native.subscribe((json) => { got.push(JSON.parse(json).n); });"));
        f.rt.pushEvent("{\"n\":1}");
        f.rt.tick();
        f.rt.pushEvent("{\"n\":2}");
        f.rt.tick();
        CHECK(log.contains("subscriber broke"));
        CHECK(f.holds("got.join() === '1,2'"));
    }

    TEST_CASE("js bridge: events pushed before anyone subscribes are dropped, like the web host") {
        EngineFixture f;
        f.rt.pushEvent("{\"n\":1}");
        f.rt.tick();
        REQUIRE(f.eval("globalThis.got = []; __cr_native.subscribe((json) => got.push(json));"));
        f.rt.tick();
        CHECK(f.holds("got.length === 0"));
    }

    TEST_CASE("js bridge: a throwing input subscriber is logged and a later one can still stop propagation") {
        LogCapture log;
        EngineFixture f;
        REQUIRE(f.eval("__cr_input.subscribe(7, () => { throw new Error('handler broke'); });"
                       "__cr_input.subscribe(7, () => true);"));
        CHECK(f.rt.dispatchInputEvent(7, "{\"type\":\"press\"}").stopped);
        CHECK_FALSE(f.rt.dispatchInputEvent(8, "{\"type\":\"press\"}").stopped);
        CHECK(log.contains("handler broke"));
    }

    TEST_CASE("js bridge: a numeric input verdict reports stopped and default-prevented separately, across subscribers") {
        EngineFixture f;
        REQUIRE(f.eval("__cr_input.subscribe(7, () => 2);"
                       "__cr_input.subscribe(7, () => undefined);"
                       "__cr_input.subscribe(9, () => 1);"
                       "__cr_input.subscribe(10, () => 0);"));
        const InputDispatchResult prevented = f.rt.dispatchInputEvent(7, "{\"type\":\"keyDown\"}");
        CHECK(prevented.defaultPrevented);
        CHECK_FALSE(prevented.stopped);
        const InputDispatchResult stopped = f.rt.dispatchInputEvent(9, "{\"type\":\"keyDown\"}");
        CHECK(stopped.stopped);
        CHECK_FALSE(stopped.defaultPrevented);
        const InputDispatchResult neither = f.rt.dispatchInputEvent(10, "{\"type\":\"keyDown\"}");
        CHECK_FALSE(neither.stopped);
        CHECK_FALSE(neither.defaultPrevented);
    }

    TEST_CASE("js bridge: input event types set quiet are not wanted until the list is cleared") {
        EngineFixture f;
        CHECK(f.rt.wantsInputEvent("wheel"));
        REQUIRE(f.eval("__cr_input.setQuietEvents('wheel transitionend');"));
        CHECK_FALSE(f.rt.wantsInputEvent("wheel"));
        CHECK_FALSE(f.rt.wantsInputEvent("transitionend"));
        CHECK(f.rt.wantsInputEvent("transitionrun"));
        CHECK(f.rt.wantsInputEvent("click"));
        REQUIRE(f.eval("__cr_input.setQuietEvents('');"));
        CHECK(f.rt.wantsInputEvent("wheel"));
    }
}
