import type {CrCoercedLength, CrUnitConverter} from "../types.js";
import {asObject, typeTag} from "./lcss.js";
import {isQuantity} from "./length-math.js";
import {quantityText} from "./length-parts.js";
import {lengthQuantity} from "./length-quantity.js";
import {percentText} from "./number-format.js";
import type {CrNode, CrQuantity} from "./types.js";

const LENGTH_VALUE_TYPES: ReadonlySet<string> = new Set<string>(["length", "length-percentage", "dimension", "percentage"]);

function isUniformRect(node: CrNode): boolean {
  if (node.top == null || node.right == null || node.bottom == null || node.left == null) {
    return false;
  }

  const top = JSON.stringify(node.top);

  return top === JSON.stringify(node.right) && top === JSON.stringify(node.bottom) && top === JSON.stringify(node.left);
}

function layoutOnlyReason(quantity: CrQuantity): string {
  const source = quantity.kind === "expr" ? "min()/max()/clamp()" : "calc()";

  return `${source} mixing percent and px values fits only layout lengths`;
}

function coercedQuantity(quantity: CrQuantity, allowMixed: boolean): CrCoercedLength {
  if (quantity.kind === "percent") return {ok: true, value: percentText(quantity.value / 100)};

  if (quantity.kind !== "mixed" && quantity.kind !== "expr") return {ok: true, value: quantity.value};

  if (allowMixed) return {ok: true, value: quantityText(quantity)};

  return {ok: false, reason: layoutOnlyReason(quantity)};
}

function coerceLengthWith(value: unknown, conv: CrUnitConverter, allowMixed: boolean): CrCoercedLength {
  if (value == null) return {ok: false, reason: "null length"};

  const node = asObject(value);
  if (node?.type === "auto" || node?.type === "none") return {ok: true, value: "auto"};

  if (node && isUniformRect(node)) return coerceLengthWith(node.top, conv, allowMixed);

  const quantity = lengthQuantity(value, conv, allowMixed ? "layout" : "px");

  return isQuantity(quantity) ? coercedQuantity(quantity, allowMixed) : {ok: false, reason: quantity.reason};
}

export function coerceLength(value: unknown, conv: CrUnitConverter): CrCoercedLength {
  return coerceLengthWith(value, conv, false);
}

export function coerceLayoutLength(value: unknown, conv: CrUnitConverter): CrCoercedLength {
  return coerceLengthWith(value, conv, true);
}

export function coerceFontSize(value: unknown, conv: CrUnitConverter): CrCoercedLength {
  const quantity = lengthQuantity(value, conv, "font");
  if (!isQuantity(quantity)) return {ok: false, reason: quantity.reason};

  if (quantity.kind === "expr") return {ok: false, reason: layoutOnlyReason(quantity)};

  return coercedQuantity(quantity, true);
}

export function isLcssLengthValue(value: unknown): boolean {
  return LENGTH_VALUE_TYPES.has(typeTag(value));
}
