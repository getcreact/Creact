import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

const SHAPES: readonly (readonly [string, string])[] = [
  ["inset(5px round 0)", "inset(5px 5px 5px 5px)"],
  ["inset(5px round 0 0 2px)", "inset(5px 5px 5px 5px round 0px 0px 2px 0px)"],
  ["inset(1px 2%)", "inset(1px 2% 1px 2%)"],
  ["inset(1px round 2px / 2px)", "inset(1px 1px 1px 1px round 2px 2px 2px 2px)"],
  ["ellipse()", "ellipse(closest-side closest-side at 50% 50%)"],
  ["ellipse(farthest-side 10px)", "ellipse(farthest-side 10px at 50% 50%)"],
  ["polygon(nonzero, 0 0, 10px 0, 0 10px)", "polygon(0px 0px, 10px 0px, 0px 10px)"],
];

const UNSUPPORTED_LENGTHS = [
  "inset(calc(1px + 1%))",
  "inset(1px round calc(1px + 1%))",
  "circle(calc(1px + 1%))",
  "ellipse(1px calc(1px + 1%))",
  "polygon(0 0, calc(1px + 1%) 0, 0 10px)",
  "inset(1cqw)",
];

describe("clip-path", () => {
  test.each(SHAPES)("%s is emitted as %s without warnings", (shape, clipPath) => {
    const result = extract(`.x{clip-path: ${shape}}`);

    expect(result.styles.x).toEqual({clipPath});
    expect(result.warnings).toEqual([]);
  });

  test.each(UNSUPPORTED_LENGTHS)("%s has a length that cannot be emitted and is dropped", (shape) => {
    const result = extract(`.x{clip-path: ${shape}}`);

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toHaveLength(1);
    expect(result.warnings[0]).toEndWith("dropped: clip-path: calc() and unsupported lengths are not supported [unsupported-value]");
  });
});
