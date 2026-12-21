import {describe, expect, test} from "bun:test";

import {CrURLSearchParams} from "../src/globals/url/search-params.js";
import {LONE_HIGH, LONE_LOW, nativeAndCrParams, PILE_OF_POO, paramsState} from "./support/search-params-pair.js";

const STRING_INITS = [
  "",
  "?",
  "??",
  "a",
  "a=",
  "=a",
  "=",
  "a=b",
  "?a=b",
  "??a=b",
  "a=b&c=d",
  "a=b&a=c&a=d",
  "a=b=c",
  "&&a=b&&c&&",
  "&",
  "a+b=c+d",
  "a%20b=c%20d",
  "a%2Bb=c%2bd",
  "%zz=%4",
  "%=%%",
  "%C3%BC=%E2%82%AC",
  "%c3%bc",
  "%FF=%FE",
  "%C3=%E2%82",
  "%C0%80=%ED%A0%80",
  "%F0%9F%92%A9=%F0%9F%92",
  "%EF%BB%BFa=b",
  "a%3Db=c%26d",
  "ü=€",
  `${PILE_OF_POO}=${PILE_OF_POO}`,
  `a${LONE_HIGH}=b${LONE_LOW}`,
  "a=b#c",
  "a\nb=c\td",
  "name=Hello World!&x=~*'()",
  "q=%2F%3F%23",
];

const OTHER_INITS: [string, unknown][] = [
  ["undefined", undefined],
  ["null", null],
  ["number", 12],
  ["boolean", true],
  [
    "pairs",
    [
      ["a", "1"],
      ["b", "2"],
      ["a", "3"],
    ],
  ],
  [
    "pairs with non-strings",
    [
      [1, 2],
      [null, undefined],
      [true, {}],
    ],
  ],
  ["empty pairs", []],
  [
    "pairs from iterables",
    [
      new Set(["a", "b"]),
      new Map([
        ["c", 1],
        ["d", 2],
      ]).keys(),
    ],
  ],
  ["record", {a: "1", b: "x y", 2: "two", 1: "one"}],
  ["record with non-string values", {a: 1, b: null, c: undefined, d: [1, 2]}],
  ["empty record", {}],
  ["record with lone surrogates", {[`k${LONE_HIGH}`]: `v${LONE_LOW}`}],
  [
    "Map",
    new Map([
      ["a", "1"],
      ["b", "2"],
    ]),
  ],
  ["function", () => {}],
];

const INVALID_PAIRS: [string, unknown][] = [
  ["short pair", [["a"]]],
  ["long pair", [["a", "b", "c"]]],
  ["string pair", ["ab"]],
  ["number pair", [1]],
  ["null pair", [null]],
];

describe("CrURLSearchParams construction matches native", () => {
  test.each(STRING_INITS.map((init): [string, string] => [JSON.stringify(init), init]))("string %s", (_, init) => {
    const [native, ours] = nativeAndCrParams(init);
    expect(paramsState(ours)).toEqual(paramsState(native));
  });

  test.each(OTHER_INITS)("%s", (_, init) => {
    const [native, ours] = nativeAndCrParams(init);
    expect(paramsState(ours)).toEqual(paramsState(native));
  });

  test.each(INVALID_PAIRS)("a %s throws a TypeError like native", (_, init) => {
    expect(() => new URLSearchParams(init as ConstructorParameters<typeof URLSearchParams>[0])).toThrow(TypeError);
    expect(() => new CrURLSearchParams(init)).toThrow(TypeError);
  });
});

describe("CrURLSearchParams construction", () => {
  test("a record ignores inherited and non-enumerable keys", () => {
    const record = Object.create({inherited: "x"}) as Record<string, string>;
    record.own = "y";
    Object.defineProperty(record, "hidden", {value: "z", enumerable: false});
    expect([...new CrURLSearchParams(record).entries()]).toEqual([["own", "y"]]);
  });

  test("copies another CrURLSearchParams instead of sharing its list", () => {
    const source = new CrURLSearchParams("a=1&b=2");
    const copy = new CrURLSearchParams(source);
    source.append("c", "3");
    expect(copy.toString()).toBe("a=1&b=2");
  });
});

describe("CrURLSearchParams serialization", () => {
  const everyAscii = `${Array.from({length: 0x80}, (_, code) => String.fromCharCode(code)).join("")}ü€${PILE_OF_POO}${LONE_HIGH}x`;

  test("encodes every ASCII code point and a few others like native", () => {
    const [native, ours] = nativeAndCrParams([[everyAscii, everyAscii]]);
    expect(ours.toString()).toBe(native.toString());
  });

  test("stores every ASCII code point and a few others like native", () => {
    const [native, ours] = nativeAndCrParams([[everyAscii, everyAscii]]);
    expect([...ours.entries()]).toEqual([...native.entries()]);
  });

  test("round trips through its own serialization", () => {
    const source = new CrURLSearchParams([["a b&c=d", "+%/?#ü"]]);
    expect([...new CrURLSearchParams(source.toString()).entries()]).toEqual([...source.entries()]);
  });
});
