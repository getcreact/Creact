import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

function transformOf(value: string): unknown {
  return styleOf(`.x{transform: ${value}}`).transform;
}

describe("transform functions", () => {
  test("a zero rotate3d axis or angle is no rotation", () => {
    expect(transformOf("rotate3d(0, 0, 0, 45deg)")).toBe("none");
    expect(transformOf("rotate3d(1, 1, 0, 0deg)")).toBe("none");
  });

  test("zero rotateX and rotateY are identities", () => {
    expect(transformOf("rotateX(0)")).toBe("none");
    expect(transformOf("rotateY(0turn)")).toBe("none");
  });

  test("an identity inside a list is left out", () => {
    expect(transformOf("rotateX(0deg) scale(2)")).toBe("scale(2, 2)");
    expect(transformOf("translate(4px,0) skewX(0deg) skewY(0) scale(2)")).toBe("translate(4px, 0px) scale(2, 2)");
  });

  test("a zero z with a unit still folds translate3d", () => {
    expect(transformOf("translate3d(10%, 2px, 0px)")).toBe("translate(10%, 2px)");
  });

  test("skew prints both angles", () => {
    expect(transformOf("skew(0, 5deg)")).toBe("skew(0deg, 5deg)");
  });

  test("zero skews are identities", () => {
    expect(transformOf("skew(0)")).toBe("none");
    expect(transformOf("skew(0deg, 0deg)")).toBe("none");
  });

  test("a list of only identities is none", () => {
    expect(transformOf("translateZ(0) scaleZ(1) perspective(none)")).toBe("none");
  });

  test.each(["scaleZ(2)", "rotate3d(0, 1, 1, 10deg)", "matrix3d(1,0,0,0,0,1,0,0,0,0,2,0,0,0,0,1)", "scale(2) rotateY(10deg)"])("%s is really 3D and drops the whole transform", (value) => {
    const result = extract(`.x{transform: ${value}}`);

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toEqual([`[creact] test.css:1:4  .x { transform: ${value} }  dropped: transform: unsupported transform function [transform]`]);
  });
});
