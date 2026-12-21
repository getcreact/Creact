import {describe, expect, test} from "bun:test";
import {transform, type Declaration} from "lightningcss";

import type {CrUnitConverter} from "../src/types";
import {objectPositionText, positionText} from "../src/values/position";
import {stripWhitespaceTokens} from "../src/values/tokens";

const converter: CrUnitConverter = {
  rootFontSizePx: 16,
  emFontSizePx: 16,
  viewportWidth: 1280,
  viewportHeight: 720,
};

function declarationOf(css: string): Declaration {
  const seen: Declaration[] = [];
  transform({
    filename: "position.css",
    code: Buffer.from(`.x { ${css} }`),
    visitor: {
      Declaration(declaration) {
        seen.push(declaration);
      },
    },
  });

  const declaration = seen[0];
  if (declaration === undefined) throw new Error(`no declaration in: ${css}`);

  return declaration;
}

function wordsOf(value: string): unknown[] {
  const declaration = declarationOf(`--position: ${value}`);
  if (declaration.property !== "custom") throw new Error(`not a token list: ${value}`);

  return stripWhitespaceTokens(declaration.value.value);
}

function parsedPosition(value: string): unknown {
  const declaration = declarationOf(`background-position: ${value}`);
  if (declaration.property !== "background-position") throw new Error(`not a position: ${value}`);

  return declaration.value[0];
}

function objectPosition(value: string): string {
  const result = objectPositionText(wordsOf(value), converter);

  return result.ok ? result.text : `dropped: ${result.reason}`;
}

function position(value: string, keywordsAsPercent: boolean): string {
  const result = positionText(parsedPosition(value), converter, {keywordsAsPercent});

  return result.ok ? result.text : `dropped: ${result.reason}`;
}

const PX_FROM_RIGHT = "offsets from right in px are not supported (use a percentage)";
const PX_FROM_BOTTOM = "offsets from bottom in px are not supported (use a percentage)";

const OBJECT_POSITIONS: readonly (readonly [string, string])[] = [
  ["center", "50% 50%"],
  ["left", "0% 50%"],
  ["top", "50% 0%"],
  ["bottom", "50% 100%"],
  ["10px", "10px 50%"],
  ["25%", "25% 50%"],
  ["bottom right", "100% 100%"],
  ["top left", "0% 0%"],
  ["center left", "0% 50%"],
  ["top center", "50% 0%"],
  ["LEFT Top", "0% 0%"],
  ["1rem 30%", "16px 30%"],
  ["left 10px", "0% 10px"],
  ["10px bottom", "10px 100%"],
  ["0 0", "0px 0px"],
  ["left 10px top", "10px 0%"],
  ["top 5px left", "0% 5px"],
  ["center top 10px", "50% 10px"],
  ["center left 10px", "10px 50%"],
  ["left 10% top 20%", "10% 20%"],
  ["right 20% bottom 10%", "80% 90%"],
  ["right -10% top", "110% 0%"],
  ["bottom 25% right 0%", "100% 75%"],
  ["right 70% top", "30% 0%"],
];

const REJECTED_OBJECT_POSITIONS: readonly (readonly [string, string])[] = [
  ["top 10px", "invalid position"],
  ["10px left", "invalid position"],
  ["left right", "invalid position"],
  ["top bottom", "invalid position"],
  ["center 10px top", "invalid position"],
  ["left 10px right 5px", "invalid position"],
  ["10px left top", "invalid position"],
  ["left 10px 20px top", "invalid position"],
  ["left top center", "invalid position"],
  ["left 10px top 5px center", "unrecognized position"],
  ["calc(10px + 5%) top", "unrecognized position"],
  ["5 5", "unrecognized position"],
  ["start", "unrecognized position"],
  ["constructor", "unrecognized position"],
  ["right 10px bottom", PX_FROM_RIGHT],
  ["left 10% bottom 4px", PX_FROM_BOTTOM],
];

describe("objectPositionText", () => {
  test.each(OBJECT_POSITIONS)("%s resolves to %s", (value, expected) => {
    expect(objectPosition(value)).toBe(expected);
  });

  test.each(REJECTED_OBJECT_POSITIONS)("%s is dropped", (value, reason) => {
    expect(objectPosition(value)).toBe(`dropped: ${reason}`);
  });

  test("an empty list is dropped", () => {
    expect(objectPositionText([], converter)).toEqual({ok: false, reason: "unrecognized position"});
  });
});

const POSITIONS_AS_PERCENT: readonly (readonly [string, string])[] = [
  ["center", "50% 50%"],
  ["right bottom", "100% 100%"],
  ["10px 1rem", "10px 16px"],
  ["30% top", "30% 0%"],
  ["left 10px top 20%", "10px 20%"],
  ["bottom 20% right 30%", "70% 80%"],
];

const POSITIONS_WITH_KEYWORDS: readonly (readonly [string, string])[] = [
  ["center", "center center"],
  ["right bottom", "right bottom"],
  ["right 25% top", "75% top"],
  ["left 10px bottom 25%", "10px 75%"],
];

const REJECTED_POSITIONS: readonly (readonly [string, string])[] = [
  ["calc(10px + 5%) 0", "position: calc() lengths are not supported"],
  ["left calc(10px + 5%) top", "position: calc() lengths are not supported"],
  ["right 10px top", `position ${PX_FROM_RIGHT}`],
  ["left bottom 10px", `position ${PX_FROM_BOTTOM}`],
];

describe("positionText", () => {
  test.each(POSITIONS_AS_PERCENT)("%s with keywords as percentages", (value, expected) => {
    expect(position(value, true)).toBe(expected);
  });

  test.each(POSITIONS_WITH_KEYWORDS)("%s with keywords kept", (value, expected) => {
    expect(position(value, false)).toBe(expected);
  });

  test.each(REJECTED_POSITIONS)("%s is dropped", (value, reason) => {
    expect(position(value, true)).toBe(`dropped: ${reason}`);
  });

  test("a value that is not a position is dropped", () => {
    expect(positionText(null, converter, {keywordsAsPercent: true})).toEqual({
      ok: false,
      reason: "unsupported position",
    });
  });
});
