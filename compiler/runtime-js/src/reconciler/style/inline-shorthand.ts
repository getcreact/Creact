import expandShorthand from "./shorthand-expansion.js";
import {isSplitShorthand} from "./shorthand-split.js";
import type {CrStyleObject} from "./types.js";
import {containsVarCall, substituteVars} from "./vars.js";

const HOST_HANDLED_SHORTHANDS: ReadonlySet<string> = new Set(["background", "overflow"]);

export default function expandInlineShorthand(style: CrStyleObject, key: string, value: unknown): CrStyleObject | null {
  if (typeof value !== "string" || !isInlineSplit(key)) return null;

  const text = containsVarCall(value) ? substituteVars(value) : value;
  if (text === null) return {};

  return expandShorthand(style, key, text);
}

function isInlineSplit(key: string): boolean {
  return isSplitShorthand(key) && !HOST_HANDLED_SHORTHANDS.has(key);
}
