import {describe, expect, test} from "bun:test";

import {CORPUS} from "./fixtures/characterization-corpus";
import EXPECTED from "./fixtures/characterization-expected.json";
import {characterize, type CrCharacterization} from "./support/characterize";
import {createAccumulator, stylesOf} from "./support/extract";

const golden = EXPECTED as unknown as Readonly<Record<string, CrCharacterization>>;

describe("characterization against the golden file", () => {
  test("the golden file records exactly the corpus entries", () => {
    expect(Object.keys(golden).sort()).toEqual(Object.keys(CORPUS).sort());
  });

  describe.each(Object.entries(CORPUS))("%s", (name, css) => {
    const actual = characterize(name, css);
    const expected = golden[name];

    test.each(["styles", "mq", "vars", "keyframes", "summary"] as const)("the %s output matches", (table) => {
      expect(actual[table]).toEqual(expected?.[table]);
    });
  });
});

describe("keyword properties", () => {
  test("the keyword arm resolves colors and lengths, never the AST type tag", () => {
    const styles = stylesOf(`.a {
      outline-width: 3px;
      outline-color: #abcdef;
      text-decoration-color: #123456;
      outline-offset: 2px;
    }`);
    expect(styles.a).toEqual({
      outlineWidth: 3,
      outlineColor: "#abcdef",
      textDecorationColor: "#123456",
      outlineOffset: 2,
    });
  });

  test("string and numeric keyword values are taken as-is", () => {
    const styles = stylesOf(`.a {
      outline-style: solid;
      border-style: dashed;
      white-space: nowrap;
      word-break: break-all;
      user-select: none;
      pointer-events: none;
      visibility: hidden;
      box-sizing: border-box;
      vertical-align: middle;
      object-fit: cover;
      object-position: center;
      tab-size: 4;
      flex-wrap: wrap;
      justify-self: center;
      justify-items: center;
      font-style: italic;
      overflow-wrap: break-word;
    }`);
    expect(styles.a).toEqual({
      outlineStyle: "solid",
      borderStyle: "dashed",
      whiteSpace: "nowrap",
      wordBreak: "break-all",
      userSelect: "none",
      pointerEvents: "none",
      visibility: "hidden",
      boxSizing: "border-box",
      verticalAlign: "middle",
      objectFit: "cover",
      objectPosition: "50% 50%",
      tabSize: 4,
      flexWrap: "wrap",
      justifySelf: "center",
      justifyItems: "center",
      fontStyle: "italic",
      overflowWrap: "break-word",
    });
  });

  test("properties outside KNOWN_PROPS reach the default arm and emit nothing", () => {
    const styles = stylesOf(`.a { float: left; direction: rtl; caption-side: top; }`);
    expect(styles.a).toEqual({});
  });
});

describe("ingesting several files", () => {
  test("re-ingesting a changed source replays every file and resets drop counts", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(`.a { color: #111111; }`, "one.css");
    accumulator.ingest(`.b { filter: url(#f); }`, "two.css");
    accumulator.ingest(`.a { color: #222222; }`, "one.css");
    expect(accumulator.snapshot()).toEqual({
      a: {color: "#222222"},
      b: {},
    });
    expect(accumulator.flushSummary()).toBe("dropped 1 unsupported features (1 filters)");
  });

  test("vars declared in one file are visible to a later file", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(`:root { --tone: #345678; }`, "vars.css");
    accumulator.ingest(`.a { color: var(--tone); }`, "use.css");
    expect(accumulator.snapshot()).toEqual({a: {color: "#345678"}});
    expect(accumulator.snapshotVars()).toEqual({tone: "#345678"});
  });
});
