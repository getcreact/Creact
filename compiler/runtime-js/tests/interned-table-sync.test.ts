import {describe, expect, test} from "bun:test";

import {DYNAMIC_KEY_BASE, DYNAMIC_VALUE_BASE, VOCAB_VERSION} from "../src/reconciler/wire/interned-table.js";
import {STATIC_KEYWORD_VALUES} from "../src/reconciler/wire/static-keyword-values.js";
import {STATIC_PROP_KEYS} from "../src/reconciler/wire/static-prop-keys.js";
import {CppProtocolSource} from "./support/cpp-protocol-source.js";

const internedTable = new CppProtocolSource("interned_table.inc");

describe("interned table stays in sync with the C++ side", () => {
  test("agrees on the vocab version", () => {
    expect(internedTable.define("CREACT_RING_VOCAB_VERSION")).toBe(VOCAB_VERSION);
  });

  test("agrees on the dynamic key base", () => {
    expect(internedTable.define("CREACT_RING_DYNAMIC_KEY_BASE")).toBe(DYNAMIC_KEY_BASE);
  });

  test("agrees on the dynamic value base", () => {
    expect(internedTable.define("CREACT_RING_DYNAMIC_VALUE_BASE")).toBe(DYNAMIC_VALUE_BASE);
  });

  test("agrees on the prop keys, in order", () => {
    expect(internedTable.stringArray("kStaticPropKeys")).toEqual([...STATIC_PROP_KEYS]);
  });

  test("agrees on the keyword values, in order", () => {
    expect(internedTable.stringArray("kStaticKeywordValues")).toEqual([...STATIC_KEYWORD_VALUES]);
  });
});
