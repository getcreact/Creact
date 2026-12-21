import {describe, expect, test} from "bun:test";

import {isSystemVar, originalOffset, rewriteSystemValues} from "../src/cascade/system-values";

function rewritten(source: string): string {
  return rewriteSystemValues(source).code;
}

describe("rewriteSystemValues", () => {
  test("safe-area env() becomes a runtime variable and keeps its fallback", () => {
    expect(rewritten(".a { padding-top: env(safe-area-inset-top, 4px); }")).toBe(".a { padding-top: var(--creact-env-safe-area-inset-top, 4px); }");
  });

  test("env() names are matched case-insensitively", () => {
    expect(rewritten(".a { top: ENV(Safe-Area-Inset-Top); }")).toBe(".a { top: var(--creact-env-safe-area-inset-top); }");
  });

  test("AccentColor and AccentColorText become runtime variables", () => {
    expect(rewritten(".a { color: AccentColor; fill: AccentColorText; }")).toBe(".a { color: var(--creact-sys-accentcolor); fill: var(--creact-sys-accentcolortext); }");
  });

  test("keyboard-inset env() becomes a runtime variable", () => {
    expect(rewritten(".a { bottom: env(keyboard-inset-height, 0px); top: env(keyboard-inset-top); }")).toBe(
      ".a { bottom: var(--creact-env-keyboard-inset-height, 0px); top: var(--creact-env-keyboard-inset-top); }",
    );
  });

  test("CSS system colors become runtime variables in color values", () => {
    expect(rewritten(".a { background: Canvas; color: CanvasText; border: 1px solid GrayText; }")).toBe(
      ".a { background: var(--creact-sys-canvas); color: var(--creact-sys-canvastext); border: 1px solid var(--creact-sys-graytext); }",
    );
    expect(rewritten(".a{background-color:ButtonFace;color:ButtonText;outline-color:Highlight;--link:LinkText;fill:HighlightText}")).toBe(
      ".a{background-color:var(--creact-sys-buttonface);color:var(--creact-sys-buttontext);outline-color:var(--creact-sys-highlight);--link:var(--creact-sys-linktext);fill:var(--creact-sys-highlighttext)}",
    );
  });

  test("system color words outside color values are left alone", () => {
    const css = ["canvas, .x ::highlight(mark) { grid-area: canvas; font-family: Canvas; }", ".a { view-transition-name: highlight; }"].join("\n");

    expect(rewritten(css)).toBe(css);
  });

  test("unquoted url() arguments are left alone", () => {
    const css = ".a { background-image: url(img/accentcolor.png); mask: URL(AccentColor.svg); }";

    expect(rewritten(css)).toBe(css);
  });

  test("strings, comments, selectors and custom property names are left alone", () => {
    const css = ['.a { content: "AccentColor"; }', "/* AccentColor */", "#accentcolor, .accentcolor { --my-accentcolor: 1; width: var(--accentcolor); }"].join("\n");

    expect(rewritten(css)).toBe(css);
  });

  test("attribute selectors and animation names are left alone", () => {
    const css = [
      "[data-tone=accentcolor] .a, [title='x]'] .b { color: red; }",
      "@keyframes accentcolor { to { opacity: 0; } }",
      ".a { animation-name: accentcolor; animation: accentcolor 1s; }",
    ].join("\n");

    expect(rewritten(css)).toBe(css);
  });

  test("a value after an untouched part is still rewritten", () => {
    expect(rewritten('.a { content: "x"; color: AccentColor; }')).toBe('.a { content: "x"; color: var(--creact-sys-accentcolor); }');
  });

  test("a sheet without system values is returned as is, with no edits", () => {
    const css = ".a { color: red; }";
    const result = rewriteSystemValues(css);

    expect(result.code).toBe(css);
    expect(result.edits).toEqual([]);
  });

  test("each replacement is recorded at its rewritten offset", () => {
    const {code, edits} = rewriteSystemValues("a{color:AccentColor;top:env( safe-area-inset-top )}");

    expect(code).toBe("a{color:var(--creact-sys-accentcolor);top:var(--creact-env-safe-area-inset-top)}");
    expect(edits).toEqual([
      {at: 8, removed: 11, inserted: 29},
      {at: 42, removed: 25, inserted: 36},
    ]);
  });
});

describe("originalOffset", () => {
  const edits = [
    {at: 4, removed: 2, inserted: 6},
    {at: 12, removed: 3, inserted: 1},
  ];

  test("offsets before the first edit are unchanged", () => {
    expect(originalOffset(edits, 0)).toBe(0);
    expect(originalOffset(edits, 3)).toBe(3);
  });

  test("offsets inside an edit map into the replaced text", () => {
    expect(originalOffset(edits, 4)).toBe(4);
    expect(originalOffset(edits, 5)).toBe(5);
    expect(originalOffset(edits, 9)).toBe(6);
  });

  test("offsets after edits are shifted back by each edit", () => {
    expect(originalOffset(edits, 10)).toBe(6);
    expect(originalOffset(edits, 11)).toBe(7);
    expect(originalOffset(edits, 13)).toBe(11);
    expect(originalOffset(edits, 20)).toBe(18);
  });

  test("no edits keeps every offset", () => {
    expect(originalOffset([], 42)).toBe(42);
  });
});

describe("isSystemVar", () => {
  test("only --creact- names are system variables", () => {
    expect(isSystemVar("--creact-sys-accentcolor")).toBe(true);
    expect(isSystemVar("--accentcolor")).toBe(false);
  });
});
