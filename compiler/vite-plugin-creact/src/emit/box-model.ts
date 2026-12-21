import {asObject, typeTag} from "../values/lcss.js";
import {dropUnrecognized, setNumericOrString} from "./support.js";
import type {CrPropertyEmitterTable, CrRectSide} from "./types.js";
import type {CrCoercedLength, CrEmitContext} from "../types.js";
import type {CrNode} from "../values/types.js";
import {coerceLayoutLength} from "../values/length-coercion.js";

export const RECT_SIDES: readonly CrRectSide[] = ["Top", "Right", "Bottom", "Left"];

export function isRect(node: CrNode | null): node is CrNode {
  return node != null && "top" in node && "right" in node && "bottom" in node && "left" in node;
}

export function rectSides<T>(rect: CrNode, read: (side: unknown) => T): Record<CrRectSide, T> {
  return {
    Top: read(rect.top),
    Right: read(rect.right),
    Bottom: read(rect.bottom),
    Left: read(rect.left),
  };
}

function sameLength(first: CrCoercedLength, second: CrCoercedLength): boolean {
  return first.ok && second.ok && first.value === second.value;
}

function emitPaddingOrMargin(context: CrEmitContext, property: string, value: unknown): void {
  const rect = asObject(value);
  if (!isRect(rect)) {
    dropUnrecognized(context, property);

    return;
  }

  const sides = rectSides(rect, (side) => coerceLayoutLength(side, context.conv));
  if (sameLength(sides.Top, sides.Bottom) && sameLength(sides.Left, sides.Right)) {
    setNumericOrString(context, `${property}Y`, sides.Top);
    setNumericOrString(context, `${property}X`, sides.Left);

    return;
  }

  for (const side of RECT_SIDES) setNumericOrString(context, `${property}${side}`, sides[side]);
}

function emitInset(context: CrEmitContext, _property: string, value: unknown): void {
  const rect = asObject(value);
  const uniform = isRect(rect) ? null : coerceLayoutLength(value, context.conv);

  for (const side of RECT_SIDES) {
    const length = uniform ?? coerceLayoutLength(rect?.[side.toLowerCase()], context.conv);
    setNumericOrString(context, side.toLowerCase(), length);
  }
}

function gapLength(value: unknown, context: CrEmitContext): CrCoercedLength {
  return typeTag(value) === "normal" ? {ok: true, value: 0} : coerceLayoutLength(value, context.conv);
}

function emitGap(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node == null) {
    dropUnrecognized(context, property);

    return;
  }

  const row = gapLength(node.row, context);
  const column = gapLength(node.column, context);
  if (sameLength(row, column)) {
    setNumericOrString(context, "gap", row);

    return;
  }

  setNumericOrString(context, "rowGap", row);
  setNumericOrString(context, "columnGap", column);
}

function emitAxisGap(context: CrEmitContext, property: string, value: unknown): void {
  setNumericOrString(context, property === "row-gap" ? "rowGap" : "columnGap", gapLength(value, context));
}

export const BOX_MODEL_EMITTERS: CrPropertyEmitterTable = {
  padding: emitPaddingOrMargin,
  margin: emitPaddingOrMargin,
  inset: emitInset,
  gap: emitGap,
  "row-gap": emitAxisGap,
  "column-gap": emitAxisGap,
};
