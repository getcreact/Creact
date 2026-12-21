import type {CrParent} from "../../reconciler/instance-types.js";
import {CrDOMRect, maxScroll} from "../geometry.js";
import {native} from "../native.js";
import {isRoot} from "../tree.js";
import type {Margin, Margins} from "./types.js";

const ZERO_MARGIN: Margin = [0, "px"];

export function parseMargin(text: string | undefined): Margins {
  const parts = (text ?? "0px").trim().split(/\s+/).filter(Boolean);
  const parsed = parts.map((part): Margin => {
    const match = /^(-?\d*\.?\d+)(px|%)?$/.exec(part);
    if (!match || (match[2] === undefined && Number(match[1]) !== 0)) {
      throw new SyntaxError(`IntersectionObserver: rootMargin '${text}' must be px or % lengths`);
    }

    return [Number(match[1]), match[2] ?? "px"];
  });
  const [top = ZERO_MARGIN, right = top, bottom = top, left = right] = parsed;

  return [top, right, bottom, left];
}

export function marginPx([value, unit]: Margin, size: number): number {
  return unit === "%" ? (value / 100) * size : value;
}

export function viewportRect(): CrDOMRect {
  const viewport = globalThis.__cr_viewport;

  return new CrDOMRect(0, 0, viewport?.width ?? 0, viewport?.height ?? 0);
}

export function clips(node: CrParent): boolean {
  const nativeShim = native();
  if (!nativeShim || isRoot(node)) return false;

  return maxScroll(nativeShim, node.hostHandle, "y") > 0 || maxScroll(nativeShim, node.hostHandle, "x") > 0;
}

export function parseThresholds(threshold: number | readonly number[]): number[] {
  const list = (Array.isArray(threshold) ? threshold : [threshold]).map(Number);
  if (list.some((value) => !(value >= 0 && value <= 1))) {
    throw new RangeError("IntersectionObserver: thresholds must be between 0 and 1");
  }

  return list.sort((a, b) => a - b);
}
