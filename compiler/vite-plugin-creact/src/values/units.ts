import type {CrUnitConverter} from "../types.js";
import {asObject} from "./lcss.js";
import type {CrViewportTerm} from "./types.js";

const CSS_PX_PER_INCH = 96;
const POINTS_PER_INCH = 72;
const PICAS_PER_INCH = 6;
const CENTIMETERS_PER_INCH = 2.54;
const MILLIMETERS_PER_INCH = 25.4;
const QUARTER_MILLIMETERS_PER_INCH = 101.6;

const DEGREES_PER_TURN = 360;
const DEGREES_PER_HALF_TURN = 180;
const GRADIANS_PER_TURN = 400;

const ABSOLUTE_UNIT_PX: Readonly<Record<string, number>> = {
  px: 1,
  pt: CSS_PX_PER_INCH / POINTS_PER_INCH,
  pc: CSS_PX_PER_INCH / PICAS_PER_INCH,
  in: CSS_PX_PER_INCH,
  cm: CSS_PX_PER_INCH / CENTIMETERS_PER_INCH,
  mm: CSS_PX_PER_INCH / MILLIMETERS_PER_INCH,
  q: CSS_PX_PER_INCH / QUARTER_MILLIMETERS_PER_INCH,
};

export const VIEWPORT_UNITS: Readonly<Record<string, CrViewportTerm>> = {
  vw: "vw",
  vh: "vh",
  vmin: "vmin",
  vmax: "vmax",
  dvw: "vw",
  dvh: "vh",
  dvmin: "vmin",
  dvmax: "vmax",
  svw: "vw",
  svh: "vh",
  svmin: "vmin",
  svmax: "vmax",
  lvw: "vw",
  lvh: "vh",
  lvmin: "vmin",
  lvmax: "vmax",
  vi: "vw",
  vb: "vh",
};

function viewportTermPx(term: CrViewportTerm, conv: CrUnitConverter): number {
  switch (term) {
    case "vw":
      return conv.viewportWidth / 100;
    case "vh":
      return conv.viewportHeight / 100;
    case "vmin":
      return Math.min(conv.viewportHeight, conv.viewportWidth) / 100;
    case "vmax":
      return Math.max(conv.viewportHeight, conv.viewportWidth) / 100;
  }
}

function relativeUnitPx(unit: string, conv: CrUnitConverter): number | null {
  if (unit === "rem") return conv.rootFontSizePx;

  if (unit === "em") return conv.emFontSizePx;

  const term = VIEWPORT_UNITS[unit];

  return term == null ? null : viewportTermPx(term, conv);
}

export function unitToPx(value: number, unit: string, conv: CrUnitConverter): number | null {
  const pxPerUnit = ABSOLUTE_UNIT_PX[unit] ?? relativeUnitPx(unit, conv);

  return pxPerUnit == null ? null : value * pxPerUnit;
}

export function lcssAngleToDeg(value: unknown): number | null {
  const angle = asObject(value);
  if (angle == null || typeof angle.value !== "number") return null;

  const amount = angle.value;

  switch (angle.type) {
    case "deg":
      return amount;
    case "rad":
      return (amount * DEGREES_PER_HALF_TURN) / Math.PI;
    case "turn":
      return amount * DEGREES_PER_TURN;
    case "grad":
      return (amount * DEGREES_PER_TURN) / GRADIANS_PER_TURN;
    default:
      return null;
  }
}

export function lcssEffectLengthPx(node: unknown, conv: CrUnitConverter): number | null {
  const outer = asObject(node);
  const inner = outer != null && outer.type === "value" ? outer.value : node;
  if (inner == null) return null;

  if (typeof inner === "number") return inner;

  const length = asObject(inner);
  if (length == null) return null;

  const dimension = length.type === "dimension" ? asObject(length.value) : length;
  if (typeof dimension?.value !== "number" || typeof dimension.unit !== "string") return null;

  return unitToPx(dimension.value, dimension.unit, conv);
}

export function coerceNumber(value: unknown): number | null {
  if (typeof value === "number") return value;

  const node = asObject(value);
  if (node == null) return null;

  if (typeof node.value === "number") return node.value;

  const inner = asObject(node.value);

  return typeof inner?.value === "number" ? inner.value : null;
}
