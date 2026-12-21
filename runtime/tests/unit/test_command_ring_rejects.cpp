#include <doctest/doctest.h>

#include "mini_driver.h"
#include "ring_encoder.h"

#include "protocol/command_ring.h"

#include <cstdint>
#include <span>

namespace creact::test {
    TEST_CASE("command ring: DEFINE_KEY ids outside the dynamic range fail the ring cleanly") {
        MiniDriver drv;
        ring::Decoder d;
        d.setDriver(&drv);

        struct Case {
            ring::DefineKind kind;
            uint32_t id;
        };
        const Case cases[] = {
            {ring::DefineKind::PropKey, 0xFFFFFFF0u},
            {ring::DefineKind::Value, 0xFFFFFFF0u},
            {ring::DefineKind::PropKey, 0x10000u},
            {ring::DefineKind::PropKey, ring::kDynamicKeyBase + ring::kMaxDynamicKeys},
            {ring::DefineKind::Value, ring::kDynamicValueBase + ring::kMaxDynamicValues},
            {ring::DefineKind::PropKey, 1},
            {ring::DefineKind::PropKey, 0},
        };
        for (const Case &c: cases) {
            CAPTURE(c.kind);
            CAPTURE(c.id);
            RingEncoder e;
            e.define(c.kind, c.id, "x");
            ring::DecodeStats st;
            bool ok = true;
            CHECK_NOTHROW(ok = d.decode(e.buf, &st));
            CHECK_FALSE(ok);
            CHECK(st.error == "DEFINE_KEY id outside the dynamic range");
        }
        CHECK(d.keyName(1) == "width");

        RingEncoder unknownKind;
        unknownKind.define(static_cast<ring::DefineKind>(2), ring::kDynamicKeyBase, "x");
        ring::DecodeStats st;
        CHECK_FALSE(d.decode(unknownKind.buf, &st));
        CHECK(st.error == "unknown DEFINE_KEY kind");
    }

    TEST_CASE("command ring: malformed streams are rejected, not mis-decoded") {
        MiniDriver drv;
        drv.createAt(1, "box");
        ring::Decoder d;
        d.setDriver(&drv);

        SUBCASE("unknown opcode") {
            RingEncoder e;
            e.u32(200);
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "unknown opcode");
        }
        SUBCASE("truncated command") {
            RingEncoder e;
            e.append(1, 1);
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(std::span(e.buf).first(e.buf.size() - 4), &st));
            CHECK(st.error == "truncated command");
        }
        SUBCASE("undefined key id") {
            RingEncoder e;
            e.beginProps(1);
            e.i32(9999, 1);
            e.endProps();
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "SET_PROPS references an undefined key id");
        }
        SUBCASE("undefined string id") {
            RingEncoder e;
            e.beginProps(1);
            e.strId(keyId(d, "cursor"), 9999);
            e.endProps();
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "SET_PROPS references an undefined string id");
        }
        SUBCASE("unknown type tag") {
            RingEncoder e;
            e.beginProps(1);
            e.entry(keyId(d, "width"), static_cast<ring::Tag>(99), 0);
            e.endProps();
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "unknown value type tag");
        }
    }

    TEST_CASE("command ring: a long-form count larger than the buffer is rejected") {
        MiniDriver drv;
        drv.createAt(1, "box");
        ring::Decoder d;
        d.setDriver(&drv);

        for (const ring::Tag tag: {ring::Tag::StrArr, ring::Tag::NumArr, ring::Tag::Utf8}) {
            CAPTURE(static_cast<int>(tag));
            RingEncoder e;
            e.beginProps(1);
            e.entry(keyId(d, "uv"), tag, 0);
            e.u32(0xFFFFFFFFu);
            e.endProps();
            ring::DecodeStats st;
            CHECK_FALSE(d.decode(e.buf, &st));
            CHECK(st.error == "truncated command");
        }
        RingEncoder define;
        define.op(ring::Op::DefineKey, static_cast<uint32_t>(ring::DefineKind::Value));
        define.u32(ring::kDynamicValueBase);
        define.u32(0xFFFFFFFFu);
        ring::DecodeStats st;
        CHECK_FALSE(d.decode(define.buf, &st));
        CHECK(st.error == "truncated command");
    }
}
