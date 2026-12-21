#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "mini_driver.h"
#include "ring_encoder.h"
#include "ring_twin_fixture.h"

#include "protocol/command_ring.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("command ring: the generated static tables are populated") {
        ring::Decoder d;
        CHECK(d.keyName(1) == "width");
        CHECK(keyId(d, "backgroundColor") != 0);
        CHECK(keyId(d, "flexDirection") != 0);
        CHECK(valueId(d, "flex") != 0);
        CHECK(valueId(d, "absolute") != 0);
        CHECK(valueId(d, "center") != 0);
        CHECK(valueId(d, "hidden") != 0);
        CHECK(ring::vocabVersion() == 4);
    }

    TEST_CASE("command ring: every tree opcode reaches the driver") {
        RecordingDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);

        RingEncoder e;
        e.create(1, ring::TypeId::Box);
        e.setRoot(1);
        e.append(1, 2);
        e.insert(2, 4, 3);
        e.remove(2, 3);
        e.destroy(3);
        e.beginProps(2);
        e.i32(keyId(d, "width"), 5);
        e.endProps();
        REQUIRE(d.decode(e.buf, nullptr));

        const std::vector<std::string> expected = {
            "setRoot 1", "append 1 2", "insert 2 4 3", "remove 2 3", "destroy 3", "setPropsDecoded 2",
        };
        CHECK(drv.calls == expected);
    }

    TEST_CASE("command ring: CREATE announces a handle and never allocates a node") {
        RecordingDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);

        SUBCASE("a handle from createPrimitive is accepted without a driver call") {
            RingEncoder e;
            e.create(9, ring::TypeId::Text);
            ring::DecodeStats st;
            CHECK(d.decode(e.buf, &st));
            CHECK(st.commands == 1);
            CHECK(drv.calls.empty());
        }
        SUBCASE("handle 0 fails the ring") {
            RingEncoder e;
            e.create(0, ring::TypeId::Box);
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "CREATE announces handle 0");
            CHECK(drv.calls.empty());
        }
    }

    TEST_CASE("command ring: the last dynamic ids are accepted") {
        MiniDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);
        const uint32_t lastKey = ring::kDynamicKeyBase + ring::kMaxDynamicKeys - 1;
        const uint32_t lastValue = ring::kDynamicValueBase + ring::kMaxDynamicValues - 1;
        RingEncoder e;
        e.define(ring::DefineKind::PropKey, lastKey, "lastKey");
        e.define(ring::DefineKind::Value, lastValue, "lastValue");
        REQUIRE(d.decode(e.buf, nullptr));
        CHECK(d.keyName(lastKey) == "lastKey");
        CHECK(d.valueText(lastValue) == "lastValue");
    }

    TEST_CASE("command ring: f64 payloads stay 8-byte aligned whatever precedes them") {
        for (int lead = 0; lead < 4; ++lead) {
            CAPTURE(lead);
            RingTwins twins;
            RingEncoder e;
            for (int i = 0; i < lead; ++i) e.op(ring::Op::Nop);
            e.beginProps(1);
            e.f64(twins.key("opacity"), 0.123456789012345);
            e.f64(twins.key("borderRadius"), 3.7000000000000002);
            e.endProps();
            REQUIRE(twins.decode(e));
            twins.setJson("{\"opacity\":0.123456789012345,\"borderRadius\":3.7000000000000002}");

            CHECK(twins.decoded()->paint.opacity == twins.parsed()->paint.opacity);
            CHECK(twins.decoded()->paint.borderRadius == twins.parsed()->paint.borderRadius);
            CHECK(twins.decoded()->paint.opacity == doctest::Approx(0.123456789).epsilon(1e-6));
        }
    }

    TEST_CASE("command ring: an empty flush is a no-op") {
        MiniDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);
        ring::DecodeStats st;
        CHECK(d.decode({}, &st));
        CHECK(st.commands == 0);
        CHECK(d.bytesDrained() == 0);
    }
}
