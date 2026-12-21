import {describe, expect, test} from "bun:test";

import formatLogArgs from "../src/globals/console/format.js";
import installConsole from "../src/globals/console.js";
import {withStack} from "./support/error-stack.js";

type FormatCase = [name: string, args: () => unknown[], expected: string];

class WithToString {
  toString(): string {
    return "custom!";
  }
}

const formatCases: FormatCase[] = [
  ["single string", () => ["hello"], "hello"],
  ["mixed args", () => ["a", 1, {b: 2}, "c"], "a 1 { b: 2 } c"],
  ["%s primitives", () => ["%s|%s|%s|%s|%s", "str", 5, -0, 3n, Symbol("q")], "str|5|-0|3n|Symbol(q)"],
  ["%s object", () => ["%s", {a: {b: 1}}], "{ a: [Object] }"],
  ["%s array", () => ["%s", [1, [2, [3]]]], "[ 1, [Array] ]"],
  ["%s own toString", () => ["%s", new WithToString()], "custom!"],
  ["%s null/undefined", () => ["%s %s", null, undefined], "null undefined"],
  ["%s Date", () => ["%s", new Date(0)], "1970-01-01T00:00:00.000Z"],
  ["%d", () => ["%d %d %d %d %d", "42", 1.5, 2n, {}, -0], "42 1.5 2n NaN -0"],
  ["%i", () => ["%i %i %i", "42.9px", 7n, "x"], "42 7n NaN"],
  ["%f", () => ["%f %f", "1.5e3", "abc"], "1500 NaN"],
  [
    "%j with cycle",
    () => {
      const cyc: Record<string, unknown> = {};
      cyc.c = cyc;

      return ["%j %j", {a: [1]}, cyc];
    },
    '{"a":[1]} [Circular]',
  ],
  ["%j undefined", () => ["%j", undefined], "undefined"],
  ["%o", () => ["%o", {a: [1]}], "{ a: [ 1, [length]: 1 ] }"],
  ["%O", () => ["%O", {a: {b: {c: {d: 1}}}}], "{ a: { b: { c: [Object] } } }"],
  ["%c", () => ["a%cb", "color: red"], "ab"],
  ["%%", () => ["100%% done %s", "x"], "100% done x"],
  ["%% alone", () => ["100%%"], "100%%"],
  ["%% after args run out", () => ["%s %% %d", "a"], "a % %d"],
  ["unknown placeholder", () => ["%x %s", "y"], "%x y"],
  ["extra args", () => ["%s", "a", "b", {c: 1}], "a b { c: 1 }"],
  ["too few args", () => ["%s and %s", "one"], "one and %s"],
  ["trailing %", () => ["ends with %", 1], "ends with % 1"],
  ["object first", () => [{a: 1}, "str", 2], "{ a: 1 } str 2"],
  ["number first", () => [1, "%s", 2], "1 %s 2"],
  ["no args", () => [], ""],
  ["strings only", () => ["a", "b"], "a b"],
  ["symbol first", () => [Symbol("s"), "x"], "Symbol(s) x"],
  ["numeric placeholders on symbols", () => ["%d %i %f", Symbol(), Symbol(), Symbol()], "NaN NaN NaN"],
  ["%s error", () => ["%s", withStack(new Error("e"), "Error: e")], "[Error: e]"],
];

describe("formatLogArgs", () => {
  test.each(formatCases)("%s", (_name, args, expected) => {
    expect(formatLogArgs(args())).toBe(expected);
  });
});

function revokedProxy(): unknown {
  const {proxy, revoke} = Proxy.revocable({}, {});
  revoke();

  return proxy;
}

function proxyWithThrowingKeys(): unknown {
  return new Proxy(
    {},
    {
      ownKeys() {
        throw new Error("trap");
      },
    },
  );
}

describe("values that throw while being inspected", () => {
  test("formatLogArgs prints a marker for each unprintable argument", () => {
    expect(formatLogArgs(["draft", revokedProxy(), proxyWithThrowingKeys(), 1])).toBe("draft [unprintable value] [unprintable value] 1");
  });

  test("formatLogArgs prints a marker for a lone unprintable argument", () => {
    expect(formatLogArgs([revokedProxy()])).toBe("[unprintable value]");
  });

  test("formatLogArgs prints a marker for an unprintable placeholder argument", () => {
    expect(formatLogArgs(["%o then %s", revokedProxy(), "ok"])).toBe("[unprintable value] then ok");
  });

  test("console.log logs the marker instead of throwing into the caller", () => {
    const lines: string[] = [];
    const host = {console: {log: (line: string) => void lines.push(line)}};
    installConsole(host);

    (host.console as unknown as Console).log("state", revokedProxy());

    expect(lines).toEqual(["state [unprintable value]"]);
  });
});
