import {describe, expect, test} from "bun:test";

import {styleOutputFiles} from "../src/extract/output";
import {createAccumulator, extract} from "./support/extract";
import {TEST_OPTIONS} from "./support/options";

const CSS = `
  .constructor { color: #ff0000; }
  .toString { width: 1px; }
  .__proto__ { height: 2px; }
  @keyframes __proto__ { from { opacity: 0; } to { opacity: 1; } }
  :root { --__proto__: 3px; }
`;

describe("names shared with Object.prototype members", () => {
  test("class names keep their own entries", () => {
    const {styles} = extract(CSS);

    expect(Object.entries(styles)).toEqual([
      ["constructor", {color: "#ff0000"}],
      ["toString", {width: 1}],
      ["__proto__", {height: 2}],
    ]);
  });

  test("keyframes and variable names keep their own entries", () => {
    const {keyframes, vars} = extract(CSS);

    expect(Object.keys(keyframes)).toEqual(["__proto__"]);
    expect(vars).toEqual(JSON.parse(`{"__proto__": "3px"}`));
  });

  test("a constructor class does not write onto Object", () => {
    extract(CSS);

    expect(Object).not.toHaveProperty("color");
  });

  test("the written style tables keep them as own keys", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(CSS, "test.css");
    const [styles, , , keyframes] = styleOutputFiles(accumulator, TEST_OPTIONS).map((file) => Object.keys(JSON.parse(file.source) as object));

    expect(styles).toEqual(["__proto__", "constructor", "toString"]);
    expect(keyframes).toEqual(["__proto__"]);
  });
});
