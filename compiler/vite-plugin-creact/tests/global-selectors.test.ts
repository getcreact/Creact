import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("global selectors", () => {
  test("* declarations become a universal context rule", () => {
    const {styles} = extract(`* { box-sizing: border-box; }`);

    expect(styles).toEqual({"&*": {boxSizing: "border-box", _target: "*", _when: {}}});
  });

  test("custom properties under * become global variables, not part of the universal rule", () => {
    const {styles, vars} = extract(`* { --tw-x: 0; width: 1px; }`);

    expect(styles["&*"]).toEqual({width: 1, _target: "*", _when: {}});
    expect(vars).toEqual({"tw-x": "0"});
  });

  test(":root/html and body declarations go to the root keys", () => {
    const {styles} = extract(`html { color: #111111; } body { background: #ffffff; } html body { font-size: 15px; }`);

    expect(styles).toEqual({
      "&:root": {color: "#111111"},
      "&body": {backgroundColor: "#ffffff", fontSize: 15},
    });
  });

  test("repeated bare root ancestors collapse into one root step", () => {
    const {styles} = extract(`html > body .z { width: 1px; }`);

    expect(styles).toEqual({"&:root > :root .z": {width: 1, _target: "z", _when: {up: [{classes: [], root: true}]}}});
  });

  test("a type-selector reset of a default-stylesheet prop survives as null", () => {
    const {styles} = extract(`h1, h2 { font-size: inherit; font-weight: inherit; }`);

    expect(styles["&h1"]).toEqual({fontSize: null, fontWeight: null, _target: "*", _when: {is: {tag: "h1"}}});
  });
});

describe("pseudo-elements", () => {
  test("::placeholder color lands on placeholderColor", () => {
    const {styles} = extract(`.f::placeholder { color: #999999; }`);

    expect(styles).toEqual({".f::placeholder": {placeholderColor: "#999999", _target: "f", _when: {}}});
  });

  test("::placeholder drops other props with a warning", () => {
    const {styles, warnings} = extract(`.f::placeholder { opacity: 0.5; }`);

    expect(styles[".f::placeholder"]).not.toHaveProperty("opacity");
    expect(warnings).toEqual(["[creact] test.css:1:19  .f::placeholder { opacity: 0.5 }  dropped: ::placeholder opacity dropped (only color applies to the input) [unsupported-value]"]);
  });

  test("::selection background lands on selectionColor", () => {
    const {styles} = extract(`::selection { background: #3366ff; }`);

    expect(styles).toEqual({"&::selection": {selectionColor: "#3366ff", _target: "*", _when: {}}});
  });

  test("::before with content warns that generated content is not supported", () => {
    const {warnings} = extract(`.a::before { content: "x"; }`);

    expect(warnings).toEqual([
      "[creact] test.css:1:1  .a::before  dropped: selector dropped: ::before generated content is not supported (creact has no generated boxes; render a real element instead) [unsupported-rule]",
    ]);
  });

  test("::after without content is dropped silently", () => {
    const {styles, warnings} = extract(`.a::after { color: red; }`);

    expect(styles).toEqual({});
    expect(warnings).toEqual([]);
  });
});
