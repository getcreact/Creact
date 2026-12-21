import {cascadeRank, SHORTHAND_LONGHANDS} from "../prop-order.js";
import {splitShorthand} from "./shorthand-split.js";
import type {CrStyleObject} from "./types.js";

export default function expandShorthand(style: CrStyleObject, shorthand: string, text: string): CrStyleObject | null {
  const longhands = splitShorthand(shorthand, text);
  if (!longhands) return null;

  for (const longhand in longhands) {
    if (isDeclaredMoreSpecifically(style, shorthand, longhand)) delete longhands[longhand];
  }

  return longhands;
}

function isDeclaredMoreSpecifically(style: CrStyleObject, shorthand: string, longhand: string): boolean {
  if (style[longhand] != null) return true;

  const rank = cascadeRank(shorthand);
  for (const key in style) {
    if (style[key] != null && cascadeRank(key) > rank && covers(key, longhand)) return true;
  }

  return false;
}

function covers(shorthand: string, longhand: string): boolean {
  return SHORTHAND_LONGHANDS[shorthand]?.includes(longhand) ?? false;
}
