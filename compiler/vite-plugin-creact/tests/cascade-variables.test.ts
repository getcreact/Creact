import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("cascade: custom properties", () => {
  test("the last declaration of a variable wins, not the one before its use", () => {
    const {styles} = extract(`:root { --w: 1px; } .a { width: var(--w); } :root { --w: 2px; }`);
    expect(styles.a).toEqual({width: 2});
  });

  test("a class-scoped variable is read at runtime by other classes, not made global", () => {
    const {styles, vars} = extract(`.dark { --bg: #000000; } .card { background-color: var(--bg, #ffffff); }`);
    expect(styles).toEqual({dark: {"--bg": "#000000"}, card: {backgroundColor: "var(--bg, #ffffff)"}});
    expect(vars).toEqual({});
  });

  test("a class-scoped variable applies to its own rules", () => {
    const {styles} = extract(`.dark { --bg: #000000; background-color: var(--bg); }`);
    expect(styles.dark).toEqual({backgroundColor: "#000000"});
  });

  test("a class-scoped variable overrides the root value for that class", () => {
    const {styles} = extract(`:root { --bg: #ffffff; } .dark { --bg: #000000; } .dark { background-color: var(--bg); }`);
    expect(styles.dark).toEqual({backgroundColor: "#000000"});
  });

  test("a hover-scoped variable changes the hovered value", () => {
    const {styles} = extract(`.a { --c: #ff0000; color: var(--c); } .a:hover { --c: #0000ff; }`);
    expect(styles.a).toEqual({color: "#ff0000", _rank: 1});
    expect(styles["a:hover"]).toEqual({color: "#0000ff", _rank: 2});
  });

  test("a root variable inside @media emits the dependent value into that query", () => {
    const {styles, mq, vars} = extract(`:root { --w: 1px; } @media (min-width: 600px) { :root { --w: 2px; } } .a { width: var(--w); }`);
    expect(styles.a).toEqual({width: 1, _rank: 1});
    expect(mq["(min-width: 600px)"]?.a).toEqual({width: 2, _rank: 2});
    expect(vars.w).toBe("1px");
  });

  test("a root variable is computed at the root, not at the using element", () => {
    const {styles} = extract(`:root { --b: 1px; --a: var(--b); } .x { --b: 2px; width: var(--a); }`);
    expect(styles.x).toEqual({width: 1});
  });

  test("@property initial-value is the fallback for an undeclared variable", () => {
    const {styles, vars} = extract(`@property --w { syntax: "<length>"; inherits: false; initial-value: 3px; } .a { width: var(--w); }`);
    expect(styles.a).toEqual({width: 3});
    expect(vars.w).toBe("3px");
  });
});
