import {describe, expect, test} from "bun:test";

import {
  DEFINE_PROP_KEY,
  DEFINE_VALUE,
  OP_APPEND_CHILD,
  OP_CREATE,
  OP_DEFINE_KEY,
  OP_DESTROY,
  OP_INSERT_BEFORE,
  OP_NOP,
  OP_REMOVE_CHILD,
  OP_RESET_TABLES,
  OP_SET_PROPS,
  OP_SET_ROOT,
  TAG_BOOL,
  TAG_F32,
  TAG_F64,
  TAG_I32,
  TAG_NULL,
  TAG_NUM_ARR,
  TAG_STR_ARR,
  TAG_STR_ID,
  TAG_UTF8,
  TYPE_IDS,
  WIRE_VERSION,
} from "../src/reconciler/wire/opcodes.js";
import {CppProtocolSource} from "./support/cpp-protocol-source.js";

const wireLayout = new CppProtocolSource("wire_layout.h");

function memberKey(name: string): string {
  return name.split("_").join("").toLowerCase();
}

function expectSameMembers(cpp: Map<string, number>, prefix: string, ts: Record<string, number>): void {
  const cppByKey = Object.fromEntries([...cpp].map(([name, value]) => [memberKey(name), value]));
  const tsByKey = Object.fromEntries(Object.entries(ts).map(([name, value]) => [memberKey(name.slice(prefix.length)), value]));

  expect(cppByKey).toEqual(tsByKey);
}

function typeIdMembers(): Record<string, number> {
  return Object.fromEntries(Object.entries(TYPE_IDS).map(([name, id]) => [`TYPE_${name.toUpperCase()}`, id]));
}

describe("ring opcodes stay in sync with the C++ side", () => {
  test("agrees on the wire version", () => {
    expect(wireLayout.constant("kWireVersion")).toBe(WIRE_VERSION);
  });

  test("agrees on the opcodes", () => {
    expectSameMembers(wireLayout.enumValues("Op"), "OP_", {
      OP_NOP,
      OP_CREATE,
      OP_DESTROY,
      OP_APPEND_CHILD,
      OP_REMOVE_CHILD,
      OP_INSERT_BEFORE,
      OP_SET_ROOT,
      OP_DEFINE_KEY,
      OP_SET_PROPS,
      OP_RESET_TABLES,
    });
  });

  test("agrees on the value tags", () => {
    expectSameMembers(wireLayout.enumValues("Tag"), "TAG_", {
      TAG_NULL,
      TAG_BOOL,
      TAG_I32,
      TAG_F32,
      TAG_F64,
      TAG_STR_ID,
      TAG_UTF8,
      TAG_STR_ARR,
      TAG_NUM_ARR,
    });
  });

  test("agrees on the define kinds", () => {
    expectSameMembers(wireLayout.enumValues("DefineKind"), "DEFINE_", {
      DEFINE_PROP_KEY,
      DEFINE_VALUE,
    });
  });

  test("agrees on the primitive type ids", () => {
    expectSameMembers(wireLayout.enumValues("TypeId"), "TYPE_", typeIdMembers());
  });
});
