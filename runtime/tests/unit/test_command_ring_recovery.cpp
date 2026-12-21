#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "mini_driver.h"
#include "ring_encoder.h"

#include "protocol/command_ring.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr uint32_t kDynamicKey = ring::kDynamicKeyBase;
        constexpr uint32_t kDynamicValue = ring::kDynamicValueBase;

        RingEncoder definesOneKeyAndValue() {
            RingEncoder e;
            e.define(ring::DefineKind::PropKey, kDynamicKey, "dynamicKey");
            e.define(ring::DefineKind::Value, kDynamicValue, "dynamic-value");

            return e;
        }

        RingEncoder undefinedStringReference(const ring::Decoder &d) {
            RingEncoder e;
            e.beginProps(1);
            e.strId(keyId(d, "cursor"), 9999);
            e.endProps();

            return e;
        }

        bool decodes(ring::Decoder &d, const RingEncoder &e, ring::DecodeStats *stats = nullptr) {
            return d.decode(e.buf, stats);
        }
    }

    TEST_CASE("command ring recovery: a failed frame resets the dynamic tables and keeps the static ones") {
        MiniDriver drv;
        drv.createAt(1, "box");
        ring::Decoder d;
        d.setDriver(&drv);
        REQUIRE(decodes(d, definesOneKeyAndValue()));
        REQUIRE(d.keyName(kDynamicKey) == "dynamicKey");

        CHECK_FALSE(decodes(d, undefinedStringReference(d)));

        CHECK(d.keyName(kDynamicKey).empty());
        CHECK(d.valueText(kDynamicValue).empty());
        CHECK(d.keyName(1) == "width");
        CHECK(valueId(d, "center") != 0);
        CHECK(decodes(d, definesOneKeyAndValue()));
        CHECK(d.keyName(kDynamicKey) == "dynamicKey");
    }

    TEST_CASE("command ring recovery: commands before the failing one apply, the rest do not, failedAt names it") {
        RecordingDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);
        RingEncoder e;
        e.append(1, 2);
        e.beginProps(2);
        e.i32(keyId(d, "width"), 5);
        e.endProps();
        const size_t failingAt = e.off();
        e.beginProps(2);
        e.i32(keyId(d, "height"), 6);
        e.strId(keyId(d, "cursor"), 9999);
        e.endProps();
        e.append(1, 3);

        ring::DecodeStats st;
        CHECK_FALSE(decodes(d, e, &st));

        const std::vector<std::string> applied = {"append 1 2", "setPropsDecoded 2"};
        CHECK(drv.calls == applied);
        CHECK(st.failedAt == failingAt);
        CHECK(st.error == "SET_PROPS references an undefined string id");
    }

    TEST_CASE("command ring recovery: RESET_TABLES forgets every dynamic id") {
        MiniDriver drv;
        drv.createAt(1, "box");
        ring::Decoder d;
        d.setDriver(&drv);
        RingEncoder e = definesOneKeyAndValue();
        e.resetTables();
        REQUIRE(decodes(d, e));
        CHECK(d.keyName(kDynamicKey).empty());
        CHECK(d.valueText(kDynamicValue).empty());

        RingEncoder use;
        use.beginProps(1);
        use.i32(uint16_t(kDynamicKey), 1);
        use.endProps();
        ring::DecodeStats st;
        CHECK_FALSE(decodes(d, use, &st));
        CHECK(st.error == "SET_PROPS references an undefined key id");
    }

    TEST_CASE("command ring recovery: a driver exception fails the frame at that command instead of escaping") {
        RecordingDriver drv;
        drv.throwOnAppend = true;
        ring::Decoder d;
        d.setDriver(&drv);
        RingEncoder e;
        e.setRoot(1);
        const size_t failingAt = e.off();
        e.append(1, 2);
        e.remove(1, 2);

        ring::DecodeStats st;
        bool ok = true;
        CHECK_NOTHROW(ok = decodes(d, e, &st));
        CHECK_FALSE(ok);
        CHECK(st.failedAt == failingAt);
        CHECK(st.error.find("driver refused appendChild") != std::string::npos);
        CHECK(drv.calls == std::vector<std::string>{"setRoot 1"});
    }

    TEST_CASE("command ring recovery: failures are logged once per incident") {
        LogCapture log;
        MiniDriver drv;
        drv.createAt(1, "box");
        ring::Decoder d;
        d.setDriver(&drv);
        const RingEncoder bad = undefinedStringReference(d);

        for (int i = 0; i < 3; ++i) CHECK_FALSE(decodes(d, bad));
        CHECK_MESSAGE(log.count("undefined string id") == 1, log.all());

        REQUIRE(decodes(d, definesOneKeyAndValue()));
        CHECK_MESSAGE(log.count("recovered") == 1, log.all());
        CHECK_FALSE(decodes(d, bad));
        CHECK_MESSAGE(log.count("undefined string id") == 2, log.all());
    }

    TEST_CASE("command ring recovery: a rejected flush reports where it failed and the engine stays usable" * doctest::skip(!CREACT_ENABLE_COMMAND_RING)) {
        EngineFixture f;
        f.driver.throwOnAppend = true;
        CHECK(f.holds("(function () {"
                      "  const u32 = new Uint32Array(__cr_engine.ring);"
                      "  const at = __cr_engine.ringDataBase >> 2;"
                      "  u32[at] = 6; u32[at + 1] = 7;"
                      "  u32[at + 2] = 3; u32[at + 3] = 1; u32[at + 4] = 2;"
                      "  return __cr_engine.flush(20) === -1 - 8;"
                      "})()"));
        CHECK(f.holds("__cr_engine.flush(__cr_engine.ringCapacity + 4) === -1"));
        f.driver.throwOnAppend = false;
        CHECK(f.holds("(function () {"
                      "  const u32 = new Uint32Array(__cr_engine.ring);"
                      "  const at = __cr_engine.ringDataBase >> 2;"
                      "  u32[at] = 3; u32[at + 1] = 1; u32[at + 2] = 2;"
                      "  return __cr_engine.flush(12) === 1;"
                      "})()"));
        CHECK(f.driver.calls.back() == "append 1 2");
    }
}
