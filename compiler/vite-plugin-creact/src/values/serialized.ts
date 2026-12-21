import {lcssColorToHex} from "./color.js";
import {asObject, typeTag} from "./lcss.js";
import {effectNum, percentText} from "./number-format.js";
import {lcssAngleToDeg, lcssEffectLengthPx} from "./units.js";
import type {CrUnitConverter} from "../types.js";
import type {CrSerialized} from "./types.js";

export function serialized(text: string): CrSerialized {
  return {ok: true, text};
}

export function unsupported(reason: string): CrSerialized {
  return {ok: false, reason};
}

export function pxText(value: unknown, conv: CrUnitConverter): string | null {
  const px = lcssEffectLengthPx(value, conv);

  return px == null ? null : `${effectNum(px)}px`;
}

export function degText(value: unknown): string | null {
  const deg = lcssAngleToDeg(value);

  return deg == null ? null : `${effectNum(deg)}deg`;
}

export function percentageOf(value: unknown): number | null {
  const node = asObject(value);

  return node?.type === "percentage" && typeof node.value === "number" ? node.value : null;
}

export function lengthPercentText(value: unknown, conv: CrUnitConverter): string | null {
  const node = asObject(value);
  if (node == null || node.type === "calc") return null;

  const percent = percentageOf(node);

  return percent == null ? pxText(node, conv) : percentText(percent);
}

export function calcFailure(value: unknown): string {
  return typeTag(value) === "calc" ? "calc() lengths are not supported" : "unsupported length";
}

export function effectColorToHex(color: unknown): string | null {
  const hex = lcssColorToHex(color);

  return hex === "currentColor" ? null : hex;
}

export function colorFailure(color: unknown): string {
  return typeTag(color) === "currentcolor" ? "currentColor is not supported" : "unsupported color";
}

export function serializeAll(items: readonly unknown[], separator: string, each: (item: unknown) => CrSerialized): CrSerialized {
  const parts: string[] = [];
  for (const item of items) {
    const result = each(item);
    if (!result.ok) return result;

    parts.push(result.text);
  }

  return serialized(parts.join(separator));
}
