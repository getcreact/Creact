import {describe, expect, test} from "bun:test";

import {declarationsStyle, extract, summaryOf} from "./support/extract";

describe("display", () => {
  test.each(["block", "inline", "inline-block", "flex", "inline-flex", "contents", "none"])("%s reaches the runtime as CSS spells it", (display) => {
    expect(declarationsStyle(`display:${display}`)).toEqual({display});
  });

  test.each([
    ["flow-root", "block"],
    ["inline flow-root", "inline-block"],
    ["inline flex", "inline-flex"],
  ])("%s collapses to %s", (value, display) => {
    expect(declarationsStyle(`display:${value}`)).toEqual({display});
  });

  test.each(["grid", "inline-grid"])("%s is kept and approximated as a single-column stack", (display) => {
    const result = extract(`.x{display:${display}}`);

    expect(result.styles.x).toEqual({display});
    expect(result.warnings).toEqual([
      `[creact] test.css:1:4  .x { display:${display} }  approximated: display: ${display} is laid out as a single-column stack (no grid tracks, placement or spans; justify-items/justify-self align items across it)`,
    ]);
  });
});

describe("flex-flow", () => {
  test.each([
    ["column wrap", "column", "wrap"],
    ["row-reverse wrap-reverse", "row-reverse", "wrap-reverse"],
    ["column", "column", "nowrap"],
    ["wrap", "row", "wrap"],
  ])("%s sets flexDirection %s and flexWrap %s", (value, flexDirection, flexWrap) => {
    expect(declarationsStyle(`flex-flow:${value}`)).toEqual({flexDirection, flexWrap});
  });
});

describe("place-* shorthands", () => {
  test("one value sets both longhands", () => {
    expect(declarationsStyle("place-items:center")).toEqual({alignItems: "center", justifyItems: "center"});
    expect(declarationsStyle("place-content:center")).toEqual({alignContent: "center", justifyContent: "center"});
    expect(declarationsStyle("place-self:auto")).toEqual({alignSelf: "auto", justifySelf: "auto"});
  });

  test("two values split into align-* and justify-*", () => {
    expect(declarationsStyle("place-items:start end")).toEqual({alignItems: "start", justifyItems: "end"});
    expect(declarationsStyle("place-content:space-between center")).toEqual({alignContent: "space-between", justifyContent: "center"});
    expect(declarationsStyle("place-self:start end")).toEqual({alignSelf: "start", justifySelf: "end"});
  });

  test("place-items: flex-start equals its longhands", () => {
    expect(declarationsStyle("place-items:flex-start")).toEqual({alignItems: "start", justifyItems: "start"});
    expect(declarationsStyle("align-items:flex-start;justify-items:flex-start")).toEqual({alignItems: "start", justifyItems: "start"});
  });

  test("place-items is not reported as an ignored grid property", () => {
    expect(extract(".x{place-items:center}").warnings).toEqual([]);
  });

  test("grid-area is reported as an ignored grid property", () => {
    expect(extract(".x{grid-area:a}").warnings).toEqual([
      "[creact] test.css:1:4  .x { grid-area:a }  dropped: grid-area ignored because creact uses flex (no CSS Grid). Use display:flex + flexBasis on children for column layouts. [unsupported-value]",
    ]);
  });
});

describe("alignment keywords", () => {
  test("baseline positions read as baseline", () => {
    expect(declarationsStyle("align-items:baseline")).toEqual({alignItems: "baseline"});
    expect(declarationsStyle("align-self:last baseline")).toEqual({alignSelf: "baseline"});
    expect(declarationsStyle("place-items:baseline")).toEqual({alignItems: "baseline", justifyItems: "baseline"});
  });

  test("justify-items: legacy left keeps the side", () => {
    expect(declarationsStyle("justify-items:legacy left")).toEqual({justifyItems: "left"});
  });

  test("justify-self, justify-items, box-sizing and contain leave no drop summary", () => {
    expect(declarationsStyle("justify-self:center;justify-items:stretch;box-sizing:border-box")).toEqual({
      justifySelf: "center",
      justifyItems: "stretch",
      boxSizing: "border-box",
    });
    expect(summaryOf(".x{justify-self:center;justify-items:stretch;box-sizing:border-box;contain:paint}")).toBeNull();
  });
});

describe("position offsets", () => {
  test("inset with two values sets the vertical and horizontal sides", () => {
    expect(declarationsStyle("inset:0 10px")).toEqual({top: 0, right: 10, bottom: 0, left: 10});
  });

  test("inset keeps viewport and percentage lengths live", () => {
    expect(declarationsStyle("inset:5vh 50%")).toEqual({top: "5vh", right: "50%", bottom: "5vh", left: "50%"});
  });

  test.each(["fixed", "sticky"])("position: %s passes through", (position) => {
    expect(declarationsStyle(`position:${position}`)).toEqual({position});
  });
});

describe("gap", () => {
  test("accepts percentages", () => {
    expect(declarationsStyle("gap:10%")).toEqual({gap: "10%"});
  });

  test("accepts live viewport lengths", () => {
    expect(declarationsStyle("column-gap:2vw")).toEqual({columnGap: "2vw"});
  });
});
