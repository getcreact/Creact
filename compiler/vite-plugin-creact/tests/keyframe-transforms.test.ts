import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

interface CrTransformPair {
  readonly still: unknown;
  readonly animated: unknown;
}

function transformPair(functions: string, declarations = ""): CrTransformPair {
  const {styles, keyframes} = extract(`.t { ${declarations}transform: ${functions}; } @keyframes k { to { ${declarations}transform: ${functions}; } }`);

  return {still: styles.t?.transform, animated: keyframes.k?.stops[0]?.props.transform};
}

function animatedTransform(functions: string): unknown {
  return transformPair(functions).animated;
}

describe("keyframe transforms", () => {
  test.each([
    ["translate(1px, 2px)", "translate(1px, 2px)"],
    ["translate(-3px, 0px)", "translate(-3px, 0px)"],
  ])("%s keeps its operands", (functions, expected) => {
    expect(animatedTransform(functions)).toBe(expected);
  });

  test.each([
    ["rotate(0.25turn)", "rotate(90deg)"],
    ["rotate(1rad)", "rotate(57.296deg)"],
    ["rotate(100grad)", "rotate(90deg)"],
  ])("%s honours its angle unit", (functions, expected) => {
    expect(animatedTransform(functions)).toBe(expected);
  });

  test.each([
    ["translateY(1rem)", "translateY(16px)"],
    ["translate(0.5rem, -1rem)", "translate(8px, -16px)"],
    ["translateX(10vh)", "translateX(72px)"],
  ])("%s resolves its lengths to px", (functions, expected) => {
    expect(animatedTransform(functions)).toBe(expected);
  });

  test.each([
    ["translateX(50%)", "translateX(50%)"],
    ["translate(50%, 25%)", "translate(50%, 25%)"],
    ["translate(10px, 25%)", "translate(10px, 25%)"],
  ])("%s keeps its percentage", (functions, expected) => {
    expect(animatedTransform(functions)).toBe(expected);
  });

  test("em resolves against the rule's own font-size on both paths", () => {
    expect(transformPair("translateY(2em)", "font-size: 10px; ")).toEqual({still: "translateY(20px)", animated: "translateY(20px)"});
  });
});

describe("keyframe transforms agree with static transforms", () => {
  test.each([
    "translate(1px, 2px)",
    "translateX(3px)",
    "translateY(-4px)",
    "rotate(45deg)",
    "rotate(0.25turn)",
    "scale(2, 3)",
    "scaleX(2)",
    "scaleY(0.5)",
    "matrix(1, 2, 3, 4, 5, 6)",
    "translate(1px, 2px) rotate(45deg) scale(2, 3) matrix(1, 2, 3, 4, 5, 6)",
    "translate(0, 0)",
    "translate(1rem, 2rem)",
    "translateX(0.5rem)",
    "translateY(-1rem)",
    "translate(1px, 2rem)",
    "translateX(1.5pt)",
    "translateY(10vh)",
    "translateX(5vw)",
    "rotate(1rad)",
    "rotate(100grad)",
    "rotate(-0.5turn)",
    "rotateZ(45deg)",
    "scale(0.95)",
    "translateX(50%)",
    "translate(50%, 25%)",
    "translateX(calc(1rem + 2px))",
    "translateX(calc(50% - 2px))",
  ])("%s serializes the same animated as static", (functions) => {
    const {still, animated} = transformPair(functions);

    expect(still).toBeString();
    expect(animated).toBe(still);
  });

  test.each(["translate3d(1px, 2px, 3px)", "rotateX(10deg)", "rotate(10deg) rotateY(4deg)"])("%s is dropped by both paths", (functions) => {
    expect(transformPair(functions)).toEqual({still: undefined, animated: undefined});
  });
});
