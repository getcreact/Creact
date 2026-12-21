import {getViewport} from "./viewport.js";
import type {CrViewportDims} from "./types.js";
import {extractCallArgs, splitTopLevelCommas} from "./text-scan.js";

export const PX_RE = /^\s*(-?\d+(?:\.\d+)?)\s*(px|rem|em|[dsl]?v(?:w|h|min|max)|vi|vb)\s*$/i;

export const VIEWPORT_UNIT_RE = /\d\s*(?:[dsl]?v(?:w|h|min|max)|vi|vb)\b/i;

const REM_PX = 16;
const FALLBACK_VW = 1280;
const FALLBACK_VH = 720;

function viewportPx(): CrViewportDims {
  const viewport = getViewport();

  return {
    width: viewport.width > 0 ? viewport.width : FALLBACK_VW,
    height: viewport.height > 0 ? viewport.height : FALLBACK_VH,
  };
}

function viewportBaseUnit(unit: string): string {
  if (unit === "vi") return "vw";

  if (unit === "vb") return "vh";

  return unit.length > 2 && unit[1] === "v" ? unit.slice(1) : unit;
}

function unitToPx(value: number, rawUnit: string): number | null {
  if (rawUnit === "px") return value;

  if (rawUnit === "rem" || rawUnit === "em") return value * REM_PX;

  const unit = viewportBaseUnit(rawUnit);
  const {width, height} = viewportPx();
  if (unit === "vw") return (value / 100) * width;

  if (unit === "vh") return (value / 100) * height;

  if (unit === "vmin") return (value / 100) * Math.min(width, height);

  if (unit === "vmax") return (value / 100) * Math.max(width, height);

  return null;
}

export function parsePx(value: string): number | null {
  const match = PX_RE.exec(value);
  if (!match) return null;

  const amount = Number(match[1]);
  if (!Number.isFinite(amount)) return null;

  return unitToPx(amount, (match[2] ?? "px").toLowerCase());
}

function clampPx(min: number | null, preferred: number | null, max: number | null): number | null {
  if (preferred == null) return min;

  const atLeastMin = min != null && preferred < min ? min : preferred;

  return max != null && atLeastMin > max ? max : atLeastMin;
}

function pxArgs(value: string, fn: string): (number | null)[] | null {
  const inner = extractCallArgs(value, fn);

  return inner == null ? null : splitTopLevelCommas(inner).map((part) => parsePx(part.trim()));
}

function knownNumbers(values: readonly (number | null)[]): number[] | null {
  const numbers: number[] = [];
  for (const value of values) {
    if (value === null) return null;

    numbers.push(value);
  }

  return numbers;
}

export function resolveMinMax(value: string, fn: "min" | "max"): number | null {
  const args = pxArgs(value, fn);
  const numbers = args && knownNumbers(args);
  if (!numbers || numbers.length === 0) return null;

  return fn === "min" ? Math.min(...numbers) : Math.max(...numbers);
}

export function resolveClamp(value: string): number | null {
  const args = pxArgs(value, "clamp");
  if (args?.length !== 3) return null;

  const [min = null, preferred = null, max = null] = args;

  return clampPx(min, preferred, max);
}
