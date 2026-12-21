import {asArray, asObject, asString, typeTag} from "../values/lcss.js";
import {kebabToCamel} from "./prop-tables.js";
import {coerceLength} from "../values/length-coercion.js";
import {setHexColor} from "./color.js";
import {RECT_SIDES, isRect, rectSides} from "./box-model.js";
import {dropUnrecognized, setNumericOrString} from "./support.js";
import type {CrPropertyEmitterTable, CrRectSide} from "./types.js";
import type {CrCoercedLength, CrEmitContext} from "../types.js";

const BORDER_WIDTH_KEYWORD_PX: Readonly<Record<string, number>> = {thin: 1, medium: 3, thick: 5};

const CORNERS = [
  ["borderTopLeftRadius", "topLeft"],
  ["borderTopRightRadius", "topRight"],
  ["borderBottomRightRadius", "bottomRight"],
  ["borderBottomLeftRadius", "bottomLeft"],
] as const;

export const CORNER_RADIUS_KEYS = CORNERS.map(([key]) => key);

export const CORNER_FIELDS = CORNERS.map(([, field]) => field);

export function borderWidth(value: unknown, context: CrEmitContext): CrCoercedLength {
  const keywordPx = BORDER_WIDTH_KEYWORD_PX[typeTag(value)];

  return keywordPx === undefined ? coerceLength(value, context.conv) : {ok: true, value: keywordPx};
}

function sideKey(side: CrRectSide | null, suffix: "Width" | "Color" | "Style"): string {
  return `border${side ?? ""}${suffix}`;
}

function emitBorderLine(context: CrEmitContext, side: CrRectSide | null, value: unknown): void {
  const line = asObject(value);
  if (line == null) {
    dropUnrecognized(context, "border");

    return;
  }

  context.out[sideKey(side, "Style")] = asString(line.style) ?? "none";
  setNumericOrString(context, sideKey(side, "Width"), borderWidth(line.width, context));
  setHexColor(context, sideKey(side, "Color"), line.color);
}

function borderLineEmitter(side: CrRectSide | null) {
  return (context: CrEmitContext, _property: string, value: unknown): void => emitBorderLine(context, side, value);
}

function allEqual(values: readonly unknown[]): boolean {
  return values.every((value) => JSON.stringify(value) === JSON.stringify(values[0]));
}

function emitBorderWidth(context: CrEmitContext, _property: string, value: unknown): void {
  const rect = asObject(value);
  if (!isRect(rect)) {
    setNumericOrString(context, "borderWidth", borderWidth(value, context));

    return;
  }

  const sides = rectSides(rect, (side) => borderWidth(side, context));
  if (allEqual(Object.values(sides))) {
    setNumericOrString(context, "borderWidth", sides.Top);

    return;
  }

  for (const side of RECT_SIDES) setNumericOrString(context, sideKey(side, "Width"), sides[side]);
}

function emitSideWidth(context: CrEmitContext, property: string, value: unknown): void {
  setNumericOrString(context, kebabToCamel(property), borderWidth(value, context));
}

type CrSideStyles<T> = Record<CrRectSide, T>;

function allKeywords(sides: CrSideStyles<string | null>): sides is CrSideStyles<string> {
  return Object.values(sides).every((style) => style !== null);
}

function emitBorderStyle(context: CrEmitContext, property: string, value: unknown): void {
  const rect = asObject(value);
  if (!isRect(rect)) {
    emitSideStyle(context, property, value);

    return;
  }

  const sides = rectSides(rect, asString);
  if (!allKeywords(sides)) {
    dropUnrecognized(context, property);

    return;
  }

  if (allEqual(Object.values(sides))) {
    context.out.borderStyle = sides.Top;

    return;
  }

  for (const side of RECT_SIDES) context.out[sideKey(side, "Style")] = sides[side];
}

function emitSideStyle(context: CrEmitContext, property: string, value: unknown): void {
  if (typeof value !== "string") {
    dropUnrecognized(context, property);

    return;
  }

  context.out[kebabToCamel(property)] = value;
}

function cornerLength(context: CrEmitContext, property: string, corner: unknown): CrCoercedLength {
  const radii = asArray(corner);
  if (radii == null) return coerceLength(corner, context.conv);

  if (radii.length === 2 && JSON.stringify(radii[0]) !== JSON.stringify(radii[1])) {
    context.warn(`${property}: elliptical corners use the horizontal radius only`);
  }

  return coerceLength(radii[0], context.conv);
}

function isPercentLength(length: CrCoercedLength): boolean {
  return typeof length.value === "string" && length.value.endsWith("%");
}

function emitBorderRadius(context: CrEmitContext, property: string, value: unknown): void {
  const node = asObject(value);
  if (node == null || !("topLeft" in node)) {
    dropUnrecognized(context, property);

    return;
  }

  const corners = CORNERS.map(([key, field]) => ({key, length: cornerLength(context, property, node[field])}));
  const lengths = corners.map((corner) => corner.length);
  const first = lengths[0];
  if (first !== undefined && isUniformRadius(lengths, first)) {
    setNumericOrString(context, "borderRadius", first);

    return;
  }

  for (const {key, length} of corners) setNumericOrString(context, key, length);
}

function isUniformRadius(lengths: readonly CrCoercedLength[], first: CrCoercedLength): boolean {
  return allEqual(lengths) && first.ok && !isPercentLength(first);
}

function emitCornerRadius(context: CrEmitContext, property: string, value: unknown): void {
  setNumericOrString(context, kebabToCamel(property), cornerLength(context, property, value));
}

export const BORDER_EMITTERS: CrPropertyEmitterTable = {
  border: borderLineEmitter(null),
  "border-top": borderLineEmitter("Top"),
  "border-right": borderLineEmitter("Right"),
  "border-bottom": borderLineEmitter("Bottom"),
  "border-left": borderLineEmitter("Left"),
  "border-width": emitBorderWidth,
  "border-top-width": emitSideWidth,
  "border-right-width": emitSideWidth,
  "border-bottom-width": emitSideWidth,
  "border-left-width": emitSideWidth,
  "border-style": emitBorderStyle,
  "border-top-style": emitSideStyle,
  "border-right-style": emitSideStyle,
  "border-bottom-style": emitSideStyle,
  "border-left-style": emitSideStyle,
  "border-radius": emitBorderRadius,
  "border-top-left-radius": emitCornerRadius,
  "border-top-right-radius": emitCornerRadius,
  "border-bottom-right-radius": emitCornerRadius,
  "border-bottom-left-radius": emitCornerRadius,
};
