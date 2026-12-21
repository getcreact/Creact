import {asObject} from "../values/lcss.js";
import type {CrEmitContext} from "../types.js";

const MIN_FONT_WEIGHT = 1;

const MAX_FONT_WEIGHT = 1000;

export const NORMAL_FONT_WEIGHT = 400;

export const BOLD_FONT_WEIGHT = 700;

const WEIGHT_WRAPPER_TYPES: ReadonlySet<string> = new Set(["absolute", "weight"]);
type CrFontWeight = number | "bolder" | "lighter";

export function clampFontWeight(weight: number): number {
  return Math.min(MAX_FONT_WEIGHT, Math.max(MIN_FONT_WEIGHT, weight));
}

function weightFromKeyword(keyword: string): CrFontWeight | null {
  if (keyword === "normal") return NORMAL_FONT_WEIGHT;

  if (keyword === "bold") return BOLD_FONT_WEIGHT;

  if (keyword === "bolder" || keyword === "lighter") return keyword;

  return null;
}

export function weightFromNode(value: unknown): CrFontWeight | null {
  if (typeof value === "number") return clampFontWeight(value);

  if (typeof value === "string") return weightFromKeyword(value);

  const node = asObject(value);
  if (node == null || typeof node.type !== "string") return null;

  return WEIGHT_WRAPPER_TYPES.has(node.type) ? weightFromNode(node.value) : weightFromKeyword(node.type);
}

export function emitFontWeight(context: CrEmitContext, _property: string, value: unknown): void {
  const weight = weightFromNode(value);
  if (weight !== null) {
    context.out.fontWeight = weight;

    return;
  }

  const type = asObject(value)?.type;
  context.drop("unsupported-value", `font-weight: ${String(type ?? value)}`);
}
