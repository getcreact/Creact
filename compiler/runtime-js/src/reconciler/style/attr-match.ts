import {attrValue} from "./element-attrs.js";
import type {CrAttrTest, CrMatchNode} from "./types.js";

export default function attrMatches(test: CrAttrTest, n: CrMatchNode): boolean {
  const [name, op, expected = "", flags] = test;
  const actual = attrValue(n, name);
  if (actual === null) return false;

  if (op === undefined) return true;

  const fold = flags === "i";
  const have = fold ? actual.toLowerCase() : actual;
  const want = fold ? expected.toLowerCase() : expected;
  switch (op) {
    case "=":
      return have === want;
    case "~=":
      return want.length > 0 && have.split(/\s+/).includes(want);
    case "|=":
      return have === want || have.startsWith(`${want}-`);
    case "^=":
      return want.length > 0 && have.startsWith(want);
    case "$=":
      return want.length > 0 && have.endsWith(want);
    case "*=":
      return want.length > 0 && have.includes(want);
  }
}
