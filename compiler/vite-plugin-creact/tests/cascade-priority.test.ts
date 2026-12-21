import {describe, expect, test} from "bun:test";

import {extract, extractFiles} from "./support/extract";

describe("cascade: importance", () => {
  test("an !important declaration is kept", () => {
    const {styles} = extract(`.a { width: 1px !important; }`);

    expect(styles.a).toEqual({width: 1, _important: ["width"]});
  });

  test("an !important declaration beats a later normal one", () => {
    const {styles} = extract(`.a { width: 1px !important; } .a { width: 2px; }`);

    expect(styles.a).toEqual({width: 1, _important: ["width"]});
  });

  test("a later !important beats an earlier !important", () => {
    const {styles} = extract(`.a { width: 1px !important; } .a { width: 2px !important; }`);

    expect(styles.a).toEqual({width: 2, _important: ["width"]});
  });

  test("an !important base declaration beats a hover variant", () => {
    const {styles} = extract(`.a { width: 1px !important; } .a:hover { width: 2px; }`);

    expect(styles.a).toEqual({width: 1, _important: ["width"]});
    expect(styles["a:hover"]).not.toHaveProperty("width");
  });

  test("an !important keyword is kept to clear inline style", () => {
    const {styles} = extract(`.a { color: unset !important; }`);

    expect(styles.a).toEqual({color: null, _important: ["color"]});
  });
});

describe("cascade: ranks across classes", () => {
  test("props no other class sets carry no rank", () => {
    const {styles} = extract(`.a { width: 1px; } .b { height: 1px; }`);

    expect(styles).toEqual({a: {width: 1}, b: {height: 1}});
  });

  test("competing props are ranked by stylesheet order", () => {
    const {styles} = extract(`.a { width: 1px; } .b { width: 2px; }`);

    expect(styles).toEqual({a: {width: 1, _rank: 1}, b: {width: 2, _rank: 2}});
  });

  test("props from rules of different order get a rank each", () => {
    const {styles} = extract(`.a { width: 1px; } .b { width: 2px; height: 2px; } .a { height: 1px; }`);

    expect(styles).toEqual({
      a: {width: 1, height: 1, _rank: {width: 1, height: 3}},
      b: {width: 2, height: 2, _rank: 2},
    });
  });

  test("a later shorthand clears an earlier class's longhand with null", () => {
    const {styles} = extract(`.long { padding-left: 24px; } .short { padding: 4px; }`);

    expect(styles).toEqual({
      long: {paddingLeft: 24, _rank: 1},
      short: {paddingX: 4, paddingY: 4, paddingLeft: null, _rank: 2},
    });
  });

  test("a :hover variant outranks a later plain rule", () => {
    const {styles} = extract(`.a:hover { width: 1px; } .b { width: 2px; }`);

    expect(styles).toEqual({"a:hover": {width: 1, _rank: 2}, b: {width: 2, _rank: 1}});
  });
});

describe("cascade: layers", () => {
  test("layer order comes from the first declaration of each layer", () => {
    const {styles} = extract(`@layer base, comp; @layer comp { .a { width: 2px; } } @layer base { .a { width: 1px; } }`);

    expect(styles.a).toEqual({width: 2});
  });

  test("unlayered styles beat layered styles", () => {
    const {styles} = extract(`.a { width: 3px; } @layer base { .a { width: 1px; } }`);

    expect(styles.a).toEqual({width: 3});
  });

  test("!important reverses layer order", () => {
    const {styles} = extract(`@layer base, comp; @layer base { .a { width: 1px !important; } } @layer comp { .a { width: 2px !important; } }`);

    expect(styles.a).toEqual({width: 1, _important: ["width"]});
  });

  test("layer order spans files", () => {
    const {styles} = extractFiles({
      "order.css": `@layer base, comp;`,
      "comp.css": `@layer comp { .a { width: 2px; } }`,
      "base.css": `@layer base { .a { width: 1px; } }`,
    });

    expect(styles.a).toEqual({width: 2});
  });
});
