import {describe, expect, test} from "bun:test";

import {createAccumulator, declarationsStyle, declarationsSummary} from "./support/extract";

describe("the keyword guard leaves ordinary values alone", () => {
  test.each([
    [`"Inter", sans-serif`, "Inter, sans-serif"],
    [`"Fira Code", monospace`, "Fira Code, monospace"],
    [`"Helvetica 55 Roman", sans-serif`, `"Helvetica 55 Roman", sans-serif`],
    ["inherit, sans-serif", '"inherit", sans-serif'],
    ["Inter", "Inter"],
  ])("font-family: %s keeps its stack", (value, fontFamily) => {
    expect(declarationsStyle(`font-family: ${value}`)).toEqual({fontFamily});
  });

  test.each(["none", "auto"])("appearance: %s keeps its keyword", (appearance) => {
    expect(declarationsStyle(`appearance: ${appearance}`)).toEqual({appearance});
  });

  test.each(["screen", "plus-lighter"])("mix-blend-mode: %s keeps its keyword", (mixBlendMode) => {
    expect(declarationsStyle(`mix-blend-mode: ${mixBlendMode}`)).toEqual({mixBlendMode});
  });

  test("object-fit keeps its keywords", () => {
    expect(declarationsStyle("object-fit: cover")).toEqual({objectFit: "cover"});
  });

  test("transition keeps a real shorthand", () => {
    expect(declarationsStyle("transition: color 1s ease 0s")).toEqual({
      transitionProperty: "color",
      transitionDuration: "1s",
      transitionTimingFunction: "ease",
      transitionDelay: "0s",
    });
  });

  test("custom properties named after a keyword are still stored", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(`:root { --tone: inherit } .a { color: #ff0000 }`, "var.css");

    expect(accumulator.snapshotVars().tone).toBe("inherit");
  });

  test.each(["inherit", "left"])("an unsupported property reports the same for float: %s", (value) => {
    expect(declarationsStyle(`float: ${value}`)).toEqual({});
    expect(declarationsSummary(`float: ${value}`)).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });
});
