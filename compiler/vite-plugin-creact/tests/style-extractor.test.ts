import {describe, expect, test} from "bun:test";

import {createAccumulator, extract, stylesOf} from "./support/extract";

describe("style-extractor", () => {
  test("flattens kebab-case property names to camelCase", () => {
    expect(stylesOf(`.foo { background-color: #3b82f6; border-radius: 8px; }`).foo).toEqual({backgroundColor: "#3b82f6", borderRadius: 8});
  });

  test("strips px from numeric values", () => {
    expect(stylesOf(`.x { font-size: 16px; }`).x).toEqual({fontSize: 16});
  });

  test("keeps percent and auto as strings", () => {
    expect(stylesOf(`.x { width: 50%; height: auto; }`).x).toEqual({width: "50%", height: "auto"});
  });

  test("splits symmetric padding shorthand into paddingX and paddingY", () => {
    expect(stylesOf(`.btn { padding: 12px 20px; }`).btn).toEqual({paddingY: 12, paddingX: 20});
  });

  test("splits asymmetric padding into top, right, bottom and left", () => {
    expect(stylesOf(`.btn { padding: 12px 8px 4px 16px; }`).btn).toEqual({paddingTop: 12, paddingRight: 8, paddingBottom: 4, paddingLeft: 16});
  });

  test("emits :hover and :active as separate ranked keys", () => {
    const styles = stylesOf(`
      .btn { background-color: #3b82f6; }
      .btn:hover { background-color: #2563eb; }
      .btn:active { background-color: #1d4ed8; }
    `);
    expect(styles).toEqual({
      btn: {backgroundColor: "#3b82f6", _rank: 1},
      "btn:hover": {backgroundColor: "#2563eb", _rank: 2},
      "btn:active": {backgroundColor: "#1d4ed8", _rank: 3},
    });
  });

  test("normalizes rgb, hsl and named colors to #rrggbb", () => {
    const styles = stylesOf(`
      .a { color: rgb(255, 0, 0); }
      .b { color: hsl(120, 100%, 50%); }
      .c { color: rebeccapurple; }
    `);
    expect(styles).toEqual({
      a: {color: "#ff0000", _rank: 1},
      b: {color: "#00ff00", _rank: 2},
      c: {color: "#663399", _rank: 3},
    });
  });

  test("maps flex layout properties to their style keys", () => {
    const styles = stylesOf(`.row {
      display: flex;
      flex-direction: row;
      justify-content: center;
      align-items: stretch;
      gap: 16px;
    }`);
    expect(styles.row).toEqual({display: "flex", flexDirection: "row", justifyContent: "center", alignItems: "stretch", gap: 16});
  });

  test("returns a snapshot that later writes do not leak into", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(`.a { color: white; }`, "x.css");
    const first = accumulator.snapshot();
    if (first.a) first.a.color = "BLACK";
    expect(accumulator.snapshot().a).toEqual({color: "#ffffff"});
  });
});

describe("style-extractor @media scoping", () => {
  test("rules after a @media block stay at top level", () => {
    const {styles, mq} = extract(`
      .a { color: red; }
      @media (min-width: 100px) { .b { color: green; } }
      .c { color: blue; }
    `);
    expect(styles).toEqual({a: {color: "#ff0000", _rank: 1}, c: {color: "#0000ff", _rank: 3}});
    expect(mq).toEqual({"(min-width: 100px)": {b: {color: "#008000", _rank: 2}}});
  });

  test("sibling @media blocks do not nest into each other", () => {
    const {mq} = extract(`
      @media (min-width: 100px) { .b { color: green; } }
      @media (max-height: 200px) { .d { color: teal; } }
    `);
    expect(mq).toEqual({
      "(min-width: 100px)": {b: {color: "#008000", _rank: 1}},
      "(max-height: 200px)": {d: {color: "#008080", _rank: 2}},
    });
  });

  test("a hover variant declared inside @media stays in that media table", () => {
    const {styles, mq} = extract(`
      .btn { color: red; }
      @media (min-width: 100px) { .btn:hover { color: green; } }
    `);
    expect(styles).toEqual({btn: {color: "#ff0000", _rank: 1}});
    expect(mq).toEqual({"(min-width: 100px)": {"btn:hover": {color: "#008000", _rank: 2}}});
  });
});

describe("text-overflow", () => {
  test.each(["ellipsis", "clip"])("%s reaches the style table", (value) => {
    expect(stylesOf(`.a { text-overflow: ${value}; }`).a).toEqual({textOverflow: value});
  });
});

describe("overflow", () => {
  test("clip passes through", () => {
    expect(stylesOf(`.a { overflow: clip; }`).a).toEqual({overflow: "clip"});
  });

  test("clip passes through per axis", () => {
    expect(stylesOf(`.a { overflow-x: clip; overflow-y: visible; }`).a).toEqual({overflowX: "clip", overflowY: "visible"});
  });

  test("overlay is the legacy alias of auto", () => {
    expect(stylesOf(`.a { overflow: overlay; }`).a).toEqual({overflow: "auto"});
  });

  test("overlay on one axis is the legacy alias of auto", () => {
    expect(stylesOf(`.a { overflow-y: overlay; }`).a).toEqual({overflowY: "auto"});
  });
});

describe("individual corner radii", () => {
  test("a corner longhand emits that corner", () => {
    expect(stylesOf(`.a { border-top-left-radius: 8px; }`).a).toEqual({borderTopLeftRadius: 8});
  });

  test("corner longhands convert units like every other length", () => {
    expect(stylesOf(`.a { border-bottom-right-radius: 0.5rem; }`).a).toEqual({borderBottomRightRadius: 8});
  });

  test("an elliptical corner keeps the horizontal radius", () => {
    expect(stylesOf(`.a { border-top-left-radius: 8px 4px; }`).a).toEqual({borderTopLeftRadius: 8});
  });

  test("the shorthand still expands to all four corners", () => {
    expect(stylesOf(`.a { border-radius: 8px 4px; }`).a).toEqual({
      borderTopLeftRadius: 8,
      borderTopRightRadius: 4,
      borderBottomRightRadius: 8,
      borderBottomLeftRadius: 4,
    });
  });
});
