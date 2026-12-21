import {describe, expect, test} from "bun:test";
import path from "node:path";

import {RUNTIME_SPLIT_SHORTHANDS} from "../src/cascade/deferred-declaration";
import {computedStyleIn} from "./support/computed-style";
import {extract} from "./support/extract";

describe("element variables: a var() another rule can change is left for the runtime", () => {
  test("a variable declared by another class is read at runtime", () => {
    const {styles} = extract(`.dark { --bg: #000; } .card { background-color: var(--bg); }`);

    expect(styles.card).toEqual({backgroundColor: "var(--bg)"});
    expect(styles.dark).toEqual({"--bg": "#000000"});
  });

  test("the root value stays the global fallback", () => {
    const {styles, vars} = extract(`:root { --bg: #fff; } .dark { --bg: #000; } .card { color: var(--bg); }`);

    expect(styles.card).toEqual({color: "var(--bg)"});
    expect(vars.bg).toBe("#ffffff");
  });

  test("a variable only the reading class declares is still resolved at build time", () => {
    const {styles} = extract(`.a { --x: 1px; width: var(--x); }`);

    expect(styles.a).toEqual({width: 1});
  });

  test("a variable only :root declares is still resolved at build time", () => {
    const {styles} = extract(`:root { --x: 2px; } .a { width: var(--x); }`);

    expect(styles.a).toEqual({width: 2});
  });

  test("a class variable reaches other classes on the same element", () => {
    const {styles} = extract(`.theme { --c: red; } .text { color: var(--c); }`);

    expect(styles.theme).toEqual({"--c": "red"});
    expect(styles.text).toEqual({color: "var(--c)"});
  });

  test("a shorthand that reads an element variable is kept whole for the runtime to split", () => {
    const {styles} = extract(`.p { --s: 4px; } .box { padding: var(--s) 8px; }`);

    expect(styles.box).toEqual({padding: "var(--s) 8px"});
  });

  test("a closed variable is expanded while the open one it reads stays", () => {
    const {styles} = extract(`.dark { --bg: #000; } .card { --c: var(--bg); color: var(--c); }`);

    expect(styles.card).toEqual({color: "var(--bg)"});
  });

  test("a variant that redeclares a variable is still resolved at build time", () => {
    const {styles} = extract(`.btn { --c: #f00; color: var(--c); } .btn:hover { --c: #00f; }`);

    expect(styles.btn).toEqual({color: "#ff0000", _rank: 1});
    expect(styles["btn:hover"]).toEqual({color: "#0000ff", _rank: 2});
  });

  test("declarations nobody reads at runtime are not emitted", () => {
    const {styles} = extract(`.a { --unused: 1px; } .b { --x: 1px; width: var(--x); }`);

    expect(styles.a).toEqual({});
    expect(styles.b).toEqual({width: 1});
  });

  test("tailwind opacity modifiers compose through the element's variables", () => {
    const {styles} = extract(`
      .bg-black { --tw-bg-opacity: 1; background-color: rgb(0 0 0 / var(--tw-bg-opacity)); }
      .bg-opacity-50 { --tw-bg-opacity: 0.5; }
    `);

    expect(styles["bg-black"]).toEqual({
      backgroundColor: "rgb(0 0 0 / var(--tw-bg-opacity))",
      "--tw-bg-opacity": "1",
      _rank: 1,
    });
    expect(styles["bg-opacity-50"]).toEqual({"--tw-bg-opacity": "0.5", _rank: 2});
  });

  test("a property the runtime cannot take is dropped with a warning", () => {
    const {styles, warnings} = extract(`.a { --g: 1fr; } .b { grid-template-columns: var(--g); }`);

    expect(styles.b).toEqual({});
    expect(warnings).toEqual(["[creact] test.css:1:23  .b { grid-template-columns: var(--g) }  dropped: grid-template-columns: element variables are not supported here [unresolved-var]"]);
  });
});

describe("element variables: inheritance", () => {
  test("a variable registered with inherits: false is marked local", () => {
    const {styles} = extract(`
      @property --tw-shadow { syntax: "*"; inherits: false; initial-value: 0 0 #0000; }
      .shadow { --tw-shadow: 0 1px 2px #000; box-shadow: var(--tw-shadow); }
      .ring { --tw-shadow: 0 0 #0000; }
    `);

    expect(styles.shadow).toEqual({
      boxShadow: "var(--tw-shadow)",
      "--tw-shadow": "0 1px 2px #000000",
      _local: ["--tw-shadow"],
      _rank: 1,
    });
  });

  test("a variable every element declares through * is local", () => {
    const {styles} = extract(`* { --o: 1; } .a { --o: 0.5; } .b { opacity: var(--o); }`);

    expect(styles.a).toEqual({"--o": "0.5", _local: ["--o"]});
  });
});

describe("element variables: names", () => {
  test("a non-ascii variable name is kept and resolved", () => {
    const css = `.p { --größe: 5px; } .c { width: var(--größe, 1px); }`;

    expect(computedStyleIn(css, ["p", "c"]).width).toBe(5);
  });
});

describe("element variables: runtime split list", () => {
  test("every shorthand the plugin defers is one the runtime splits", async () => {
    const module = path.resolve(import.meta.dir, "../../runtime-js/src/reconciler/style/shorthand-split.ts");
    const {SPLIT_SHORTHANDS} = (await import(module)) as {SPLIT_SHORTHANDS: readonly string[]};

    expect(RUNTIME_SPLIT_SHORTHANDS.filter((key) => !SPLIT_SHORTHANDS.includes(key))).toEqual([]);
  });
});
