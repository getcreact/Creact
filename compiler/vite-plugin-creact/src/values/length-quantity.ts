import type {CrUnitConverter} from "../types.js";
import {asObject, typeTag} from "./lcss.js";
import {evaluateCalc, isQuantity} from "./length-math.js";
import {quantityText, viewportQuantity} from "./length-parts.js";
import type {CrNode, CrQuantityResult} from "./types.js";
import {unitToPx, VIEWPORT_UNITS} from "./units.js";

type CrLengthMode = "px" | "layout" | "font";

const LENGTH_WRAPPER_TYPES: ReadonlySet<string> = new Set(["length-percentage", "length", "value"]);

const MATH_NODE_TYPES: ReadonlySet<string> = new Set(["function", "sum", "product"]);

function unitQuantity(value: number, unit: string, conv: CrUnitConverter, mode: CrLengthMode): CrQuantityResult {
  if (mode === "font" && unit === "em") return {kind: "percent", value: value * 100};

  const viewport = VIEWPORT_UNITS[unit];
  if (mode === "layout" && viewport != null) return viewportQuantity(value, viewport);

  const px = unitToPx(value, unit, conv);

  return px == null ? {reason: `unsupported unit "${unit}"`} : {kind: "px", value: px};
}

function dimensionQuantity(node: CrNode, conv: CrUnitConverter, mode: CrLengthMode): CrQuantityResult | null {
  const dimension = asObject(node.value);
  if (dimension == null || typeof dimension.value !== "number") return null;

  if (typeof dimension.unit !== "string") return {kind: "number", value: dimension.value};

  return unitQuantity(dimension.value, dimension.unit, conv, mode);
}

export function lengthQuantity(value: unknown, conv: CrUnitConverter, mode: CrLengthMode = "px"): CrQuantityResult {
  if (typeof value === "number") return {kind: "number", value};

  const node = asObject(value);
  if (node == null) return {reason: `unsupported length scalar ${String(value)}`};

  const type = typeTag(node);

  if (type === "percentage" && typeof node.value === "number") {
    return {kind: "percent", value: node.value * 100};
  }

  if (type === "dimension") {
    const quantity = dimensionQuantity(node, conv, mode);
    if (quantity != null) return quantity;
  }

  const resolveLeaf = (leaf: unknown): CrQuantityResult => lengthQuantity(leaf, conv, mode);
  if (LENGTH_WRAPPER_TYPES.has(type) && node.value != null) return resolveLeaf(node.value);

  if (type === "calc" && node.value != null) return evaluateCalc(node.value, resolveLeaf);

  if (MATH_NODE_TYPES.has(type)) return evaluateCalc(node, resolveLeaf);

  if (typeof node.unit === "string" && typeof node.value === "number") {
    return unitQuantity(node.value, node.unit, conv, mode);
  }

  return {reason: "unrecognized length shape"};
}

export function transformLengthText(value: unknown, conv: CrUnitConverter): string | null {
  const quantity = lengthQuantity(value, conv);
  if (!isQuantity(quantity) || quantity.kind === "expr") return null;

  return quantityText(quantity.kind === "number" ? {kind: "px", value: quantity.value} : quantity);
}
